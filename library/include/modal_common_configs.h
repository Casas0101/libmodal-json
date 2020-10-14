/*******************************************************************************
 * Copyright 2020 ModalAI Inc.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * 4. The Software is used solely in conjunction with devices provided by
 *    ModalAI Inc.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 ******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <modal_json.h>


/**
 * This is the default and recommended config file path and is used by both
 * voxl-vision-px4 and voxl-apriltag-server. However other projects can elect
 * to have their own independant config files if they wish.
 */
#define APRILTAG_CONFIG_PATH	"/etc/modalai/apriltags.conf"

/*
 * recommended sane but arbitrary limit on number of tags in one config file to
 * allow for static memory allocation. You can ignore this and set your own
 * limit if you want, both functions here allow setting max through arguments.
 */
#define MAX_APRILTAGS_IN_CONFIG 64


/**
 * An apriltag can be flagged by the user as fixed, static, or dynamic.
 *
 * "fixed": The tag is at a known location in space as described by the
 * T_tag_wrt_fixed vector and R_tag_to_fixed rotation matrix. These fixed tags
 * are used by voxl-vision-px4 for apriltag relocalization.
 *
 * "static": A static tag can be trusted to be static (not moving) but does not
 * have a known location. For example, a landing pad.
 *
 * "dynamic": A dynamic tag can be expected to be in motion such as an object to
 * be tracked or followed dynamically.
 */
#define LOCATION_T_STRINGS {"fixed","static","dynamic"}
typedef enum location_t{
	LOCATION_FIXED		= 0,
	LOCATION_STATIC		= 1,
	LOCATION_DYNAMIC	= 2
} location_t;


// struct to contain all data from each single tag entry in config file
typedef struct apriltag_conf_t{
	int tag_id;						///< ID of the tag
	char name[64];					///< apriltag name, e.g. "landing pad"
	location_t location;			///< location type: fixed, static, or dynamic
	double T_tag_wrt_fixed[3];		///< translation vector
	double R_tag_to_fixed[3][3];	///< rotation matrix
} apriltag_conf_t;



/**
 * @brief      print out an array of apriltag configuration structs
 *
 * @param      t       pointer to conf struct array
 * @param[in]  n_tags  number of tags to print
 */
void print_apriltag_config(apriltag_conf_t* t, int n_tags);


/**
 * @brief      Reads an apriltag configuration file.
 *
 * @param[in]  path    file path, usually APRILTAG_CONFIG_PATH
 * @param      t       pointer to array of config structs to write out to
 * @param      n_tags  pointer to write out number of tags parsed from the file
 * @param[in]  max_t   The maximum number of tags that array t can hold
 *
 * @return     0 on success, -1 on failure
 */
int read_apriltag_config_file(const char* path, apriltag_conf_t* t, int* n_tags, int max_t);




////////////////////////////////////////////////////////////////////////////////

/**
 * This is the default and recommended config file path and is used by both
 * voxl-qvio-server, voxl-vins-server, and voxl-apriltag-server.
 * However other projects can elect to have their own independant config files
 * if they wish.
 */
#define CAMERA_CAL_PATH	"/data/modalai/cameras.cal"

/*
 * recommended sane but arbitrary limit on number of calibrations in one config
 * file to allow for static memory allocation. You can ignore this and set your
 * own limit if you want, both functions here allow setting max through
 * arguments.
 */
#define MAX_CAMERA_CALS_IN_CONFIG 8

/**
 * A lens can be calibrated with the follow models
 *
 *  - none: No distortion model
 *
 *  - poly4: Four parameter polynomial [k1, k2, p1, p2] plumb-line (a.k.a.,
 *    Brown-Conrady) model [D. C. Brown, "Photometric Engineering", Vol. 32, No.
 *    3, pp.444-462 (1966)]. Compatible with the oldest Caltech Matlab
 *    Calibration Toolbox (http://www.vision.caltech.edu/bouguetj/calib_doc/).
 *    To fill from OpenCV, declare cv::Mat for distortions with 5 rows (1
 *    columns), set it to zeros and use flag cv::CALIB_FIX_K3 with
 *    cv::calibrateCamera.
 *
 *  - poly5: Five parameter polynomial [k1, k2, p1, p2, k3] plumb-line model.
 *    Compatible with current Matlab toolbox.  To fill from OpenCV, declare
 *    cv::Mat for distortions with 5 rows, use flag cv::CALIB_FIX_K4 use
 *    cv::calibrateCamera.
 *
 *  - poly8: Eight parameter rational polynomial (\i i.e.,
 *    CV_CALIB_RATIONAL_MODEL) [k1, k2, p1, p2, k3, k4, k5, k6].
 *
 *  - fisheye: FishEye model [S.Shah, "Intrinsic Parameter Calibration
 *    Procedure for a (High-Distortion) Fish-eye Lens Camera with Distortion
 *    Model and Accuracy Estimation"]. To fill from OpenCV, use
 *    cv::fisheye::calibrate.
 */
#define DISTORION_MODEL_T_STRINGS {"none", "poly4", "poly5", "poly8", "fisheye"}
typedef enum distortion_model_t{
	DISTORTION_MODEL_NONE		= 0,
	DISTORTION_MODEL_POLY4		= 1,
	DISTORTION_MODEL_POLY5		= 2,
	DISTORTION_MODEL_POLY8		= 3,
	DISTORTION_MODEL_FISHEYE	= 4
} distortion_model_t;


/**
 * Struct to contain all data for a single camera calibration.
 * A single calibration file may contain multiple calibrations for the same cam!
 *
 */
typedef struct camera_cal_t{
	char name[64];				///< camera name, e.g. "tracking0" "stereo_left0" "stereo_right_0"
	int is_default;				///< flag to indicate if this calibration is default (1) or custom (0)
	int width_pixels;			///< resolution width used for this calibration
	int height_pixels;			///< resolution height used for this calibration
	double focal_length[2];		///< focal length in xy in pixels
	double principle_point[2];	///< principle point in xy in pixels
	distortion_model_t model;	///< distortion model
	double coefficients[8];		///< array of coefficients, order determined by model
} camera_cal_t;


/**
 * @brief      print out an array of apriltag configuration structs
 *
 * @param      t     pointer to conf struct array
 * @param[in]  n     number of tags to print
 */
void print_camera_cal(camera_cal_t* t, int n);


/**
 * @brief      Reads a camera calibration file.
 *
 * @param[in]  path    file path, usually CAMERA_CAL_PATH
 * @param      t       pointer to array of camera_cal_t structs to write out to
 * @param      n_tags  pointer to write out number of calibrations parsed from the file
 * @param[in]  max_t   The maximum number of calibrations that array t can hold
 *
 * @return     0 on success, -1 on failure
 */
int read_camera_cal_file(const char* path, camera_cal_t* t, int* n_cams, int max_t);


/**
 * @brief      Finds a camera calibration with specified camera name in an array
 *             of camera calibrations.
 *
 *             This is used to grab the camera calibration that you want after
 *             loading everything from a file. If multiple calibrations exist
 *             with the desired name then the first non-default one will be
 *             returned. If no non-default calibrations exist then a default one
 *             will be returned if it exists.
 *
 * @param[in]  name   The camera name, e.g. "tracking0"
 * @param[in]  array  array of camera_cal_t structs to search through
 * @param[in]  n      number of calibrations in array
 * @param[out] out    pointer to user's camera_cal_t struct to write out to
 *
 * @return     0 on success, -1 on failure
 */
int find_camera_cal_in_array(const char* name, camera_cal_t* array, int n, camera_cal_t* out);


////////////////////////////////////////////////////////////////////////////////

/**
 * This is the default and recommended config file path and is used by both
 * voxl-qvio-server, voxl-vins-server, voxl-dfs-server, and voxl-vision-px4.
 * However other projects can elect to have their own independant config files
 * if they wish.
 */
#define EXTRINSICS_PATH	"/etc/modalai/extrinsics.conf"

/*
 * Recommended sane but arbitrary limit on number of extrinsics in one config
 * file to allow for static memory allocation. You can ignore this and set your
 * own limit if you want, both functions here allow setting max through
 * arguments.
 */
#define MAX_EXTRINSICS_IN_CONFIG 16


/**
 * struct to contain all data from each single entry in config file
 *
 * There may be multiple extrinsic entries in a single config file, and multiple
 * entries with the same parent and child. For example a default and custom
 * calibrated entry may both be present for the relation between an imu and
 * camera. It is up to the calling process to decide which entry they want to
 * use.
 *
 * The rotation is populated in both rotation matrix and tait-bryan format. The
 * user may populate either field in the config file and the read function will
 * automatically populate the other field. Note that the Tait-Bryan angle is in
 * the intrinsic XYZ sequency (Roll, then pitch, then yaw) for ease of use when
 * doing camera-IMU extrinsic relations in the field. This is not the same order
 * as the aerospace yaw-pitch-roll (ZYX) sequence.
 *
 * The following online rotation calculator is useful for experimenting with
 * rotation sequences: https://www.andre-gaschler.com/rotationconverter/
 */
typedef struct extrinsic_t{
	char parent_name[64];			///< parent frame name, e.g. "imu0"
	char child_name[64];			///< child name, e.g. "tracking0" (camera)
	int is_default;					///< flag to indicate if this is default (1) or custom (0)
	double T_child_wrt_parent[3];	///< translation vector, eg location of camera wrt imu frame
	double R_child_to_parent[3][3];	///< rotation matrix, eg from imu to camera frame
	double tait_bryan_RPY_deg[3];	///< intrinsic Tait-Bryan angles in XYZ (Roll Pitch Yaw) sequence in degrees
} extrinsic_t;


/**
 * @brief      print out an array of extrinsic configuration structs
 *
 * @param      t       pointer to extrinsic struct array
 * @param[in]  n_tags  number of extrinsic config structs to print
 */
void print_extrinsic_conf(extrinsic_t* t, int n);


/**
 * @brief      Reads an extrinsic configuration file.
 *
 * @param[in]  path    file path, usually EXTRINSICS_PATH
 * @param      t       pointer to array of config structs to write out to
 * @param      n_tags  pointer to write out number of tags parsed from the file
 * @param[in]  max_t   The maximum number of extrinsic structs that array t can hold
 *
 * @return     0 on success, -1 on failure
 */
int read_extrinsic_conf_file(const char* path, extrinsic_t* t, int* n_confs, int max_t);


/**
 * @brief      Finds an extrinsic configuration with specified parent and child
 *             in an array of extrinsics.
 *
 *             This is used to grab the extrinsic configuration that you want
 *             after loading everything from a file. If multiple extrinsic
 *             configurations exist with the desired parent and child then the
 *             first non-default one will be returned. If no non-default
 *             configurations exist then a default one will be returned if it
 *             exists.
 *
 * @param[in]  parent  The parent frame, e.g. "imu0"
 * @param[in]  child   The child frame, e.g. "tracking0" camera
 * @param      out     pointer to user's extrinsic_t struct to write out to
 * @param      t       array of extrinsic_t structs to search through
 * @param[in]  n       number of structs in array t
 *
 * @return     0 on success, -1 on failure
 */
int find_extrinsic_in_array(const char* parent, const char* child, extrinsic_t* out, extrinsic_t* t, int n);


/**
 * @brief      Convert a rotation matric to a Tait-Bryan intrinsic XYZ (Roll
 *             Pitch Yaw) rotation sequence in degrees
 *
 *             Unlike the rc_math library which consistently uses the more
 *             common aerospace-standard ZYX Tait-Bryan rotation sequence in
 *             radians, this function uses the XYZ Tait-Bryan rotation sequence
 *             in degrees. The reason for this is that a primary use for the
 *             extrinsics config file is setting the IMU-to-Camera extrinsic
 *             relation which is most easily done in the field by observation in
 *             units of degrees instead of radians. Also, since the camera Z
 *             axis points out the lens, it is helpful for the last step in the
 *             rotation sequence to rotate the camera about its lens after
 *             getting rotating it to point in the right direction by Roll and
 *             Pitch.
 *
 *             Note that a rotation sequence that intrinsically rotates a
 *             coordinate frame A to align with coordinate frame B will convert
 *             to a rotation matrix that rotates a vector from being represented
 *             in frame B to frame A.
 *
 * @param[in]  R     Rotation Matrix
 * @param[out] tb    resulting Tait-Bryan intrinsic XYZ (Roll Pitch Yaw)
 *                   rotation sequence in degrees
 */
void rotation_matrix_to_tait_bryan_xyz_degrees(double R[3][3], double tb[3]);


/**
 * @brief      convert Tait-Bryan intrinsic XYZ (Roll Pitch Yaw) rotation
 *             sequence in degrees to a rotation matrix
 *
 *             Unlike the rc_math library which consistently uses the more
 *             common aerospace-standard ZYX Tait-Bryan rotation sequence in
 *             radians, this function uses the XYZ Tait-Bryan rotation sequence
 *             in degrees. The reason for this is that a primary use for the
 *             extrinsics config file is setting the IMU-to-Camera extrinsic
 *             relation which is most easily done in the field by observation in
 *             units of degrees instead of radians. Also, since the camera Z
 *             axis points out the lens, it is helpful for the last step in the
 *             rotation sequence to rotate the camera about its lens after
 *             getting rotating it to point in the right direction by Roll and
 *             Pitch.
 *
 *             Note that a rotation sequence that intrinsically rotates a
 *             coordinate frame A to align with coordinate frame B will convert
 *             to a rotation matrix that rotates a vector from being represented
 *             in frame B to frame A.
 *
 * @param[in]  tb    tait-bryan intrinsic XYZ (Roll Pitch Yaw) rotation sequence
 * @param[out] R     Resulting rotation matrix
 */
void tait_bryan_xyz_degrees_to_rotation_matrix(double tb[3], double R[3][3]);

