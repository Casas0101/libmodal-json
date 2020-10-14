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


#include <modal_json.h>
#include <modal_common_configs.h>



#define APRILTAG_CONFIG_FILE_HEADER "\
/**\n\
 * Apriltag Configuration File\n\
 * This file is used by both voxl-vision-px4 and voxl-apriltag-server.\n\
 *\n\
 * An apriltag can be flagged by the user as fixed, static, or dynamic.\n\
 *\n\
 *  - fixed: The tag is at a known location in space as described by the\n\
 *    T_tag_wrt_fixed vector and R_tag_to_fixed rotation matrix. These fixed\n\
 *    tags are used by voxl-vision-px4 for apriltag relocalization.\n\
 *\n\
 *  - static: A static tag can be trusted to be static (not moving) but does not\n\
 *    have a known location. For example, a landing pad.\n\
 *\n\
 *  - dynamic: A dynamic tag can be expected to be in motion such as an object\n\
 *    to be tracked or followed dynamically.\n\
 *\n\
 *\n\
 * If the tag is fixed then you must specify its location and rotation relative\n\
 * to the fixed reference frame. Otherwise the translation and rotation\n\
 * parameters can be ignored.\n\
 *\n\
 * The name parameter is currently only used for info prints but can be helpful\n\
 * for the user to keep track of what tag is which.\n\
 *\n\
 * Currently only 36h11 apriltags are supported\n\
 */\n"



void print_apriltag_config(apriltag_conf_t* t, int n_tags)
{
	int i,j;
	const char* loc_strings[] = LOCATION_T_STRINGS;

	printf("%d apriltags:\n", n_tags);

	for(i=0; i<n_tags; i++){
		printf("#%d:\n",i);
		printf("    tag id:          %d\n", t[i].tag_id);
		printf("    name:            %s\n", t[i].name);
		printf("    location:        %s\n", loc_strings[t[i].location]);
		printf("    T_tag_wrt_fixed:");
		for(j=0;j<3;j++) printf("%4.1f ",t[i].T_tag_wrt_fixed[j]);
		printf("\n    R_tag_to_fixed: ");
		for(j=0;j<3;j++) printf("%4.1f ", t[i].R_tag_to_fixed[0][j]);
		printf("\n                    ");
		for(j=0;j<3;j++) printf("%4.1f ", t[i].R_tag_to_fixed[1][j]);
		printf("\n                    ");
		for(j=0;j<3;j++) printf("%4.1f ", t[i].R_tag_to_fixed[2][j]);
		printf("\n");
	}
	return;
}


int read_apriltag_config_file(const char* path, apriltag_conf_t* t, int* n_tags, int max_t)
{
	// vars and defaults
	int i, n;
	double default_T[3]    = { 0,  0,  0};
	double default_R[3][3] ={{ 0, -1,  0}, \
							 { 1,  0,  0}, \
							 { 0,  0,  1}};
	const char* loc_strings[] = LOCATION_T_STRINGS;
	const int n_loc_strings = sizeof(loc_strings)/sizeof(loc_strings[0]);


	//sanity checks
	if(t==NULL || n_tags==NULL){
		fprintf(stderr, "ERROR in %s, received NULL pointer\n", __FUNCTION__);
		return -1;
	}
	if(max_t<2){
		fprintf(stderr, "ERROR in %s, maximum number of apriltags must be >=2\n", __FUNCTION__);
		return -1;
	}

	// check if the file exists and make a new one if not
	int ret = json_make_empty_file_with_header_if_missing(path, APRILTAG_CONFIG_FILE_HEADER);
	if(ret < 0) return -1;
	else if(ret>0) fprintf(stderr, "Created new empty json file: %s\n", path);

	// read the data in
	cJSON* parent = json_read_file(path);
	if(parent==NULL) return -1;

	// file structure is just one big array of apriltag config structures
	cJSON* apriltag_json = json_fetch_array_and_add_if_missing(parent, "apriltags", &n);
	if(n > max_t){
		fprintf(stderr, "ERROR found %d apriltags in file but maximum number of tags is set to %d\n", n, max_t);
		return -1;
	}

	// Empty file found, so add two new empty objects to the array.
	// Defaults will be added by json_fetch_xxx helpers next
	if(n == 0){
		cJSON_AddItemToArray(apriltag_json, cJSON_CreateObject());
		cJSON_AddItemToArray(apriltag_json, cJSON_CreateObject());
		n = 2;
		json_set_modified_flag(1); // log that we modified the parent
	}

	// copy out each item in the array
	for(i=0; i<n; i++){
		cJSON* item = cJSON_GetArrayItem(apriltag_json, i);
		json_fetch_int_with_default(		item, "tag_id",			&t[i].tag_id, i);
		json_fetch_string_with_default(		item, "name",			t[i].name, 64, "default_name");
		json_fetch_enum_with_default(		item, "location",		(int*)&t[i].location, loc_strings,	n_loc_strings,	0);
		json_fetch_fixed_vector_with_default(item,"T_tag_wrt_fixed",t[i].T_tag_wrt_fixed, 3, default_T);
		json_fetch_fixed_matrix_with_default(item,"R_tag_to_fixed",	&t[i].R_tag_to_fixed[0][0], 3, 3, &default_R[0][0]);
	}

	// check if we got any errors in that process
	if(json_get_parse_error_flag()){
		fprintf(stderr, "failed to parse data in %s\n", path);
		cJSON_Delete(parent);
		return -1;
	}

	// write modified data to disk if neccessary
	if(json_get_modified_flag()){
		printf("The JSON apriltag data was modified during parsing, saving the changes to disk\n");
		json_write_to_file_with_header(path, parent, APRILTAG_CONFIG_FILE_HEADER);
	}
	cJSON_Delete(parent);
	*n_tags = n;
	return 0;
}



////////////////////////////////////////////////////////////////////////////////

#define CAMERA_CAL_FILE_HEADER "\
/**\n\
 * Camera Calibration File\n\
 * This file is used by voxl-qvio-server, voxl-vins-server, voxl-dfs-server,\n\
 * voxl-apriltag-server and probably many more. It's designed to consolidate all\n\
 * camera calibrations including default values into one file.\n\
 * \n\
 * This single calibration file may contain multiple calibrations for the same\n\
 * camera as well as multiple cameras. You may also have multiple calibrations\n\
 * with different lens distortion models for the same camera for use with\n\
 * multiple services that may have different requirements.\n\
 * \n\
 * We recommend leaving the default camera calibrations here with the is_default\n\
 * flag set to true. Custom calibrations can be added with is_default set to false \n\
 * indicating to services that they should use the custom calibration instead and\n\
 * ignore the default one. But then you can always refer back to the default one.\n\
 * \n\
 * A lens can be calibrated with the follow models\n\
 *\n\
 *  - none: No distortion model\n\
 *\n\
 *  - poly4: Four parameter polynomial [k1, k2, p1, p2] plumb-line (a.k.a.,\n\
 *    Brown-Conrady) model [D. C. Brown, 'Photometric Engineering', Vol. 32, No.\n\
 *    3, pp.444-462 (1966)]. Compatible with the oldest Caltech Matlab\n\
 *    Calibration Toolbox (http://www.vision.caltech.edu/bouguetj/calib_doc/).\n\
 *    To fill from OpenCV, declare cv::Mat for distortions with 5 rows (1\n\
 *    columns), set it to zeros and use flag cv::CALIB_FIX_K3 with\n\
 *    cv::calibrateCamera.\n\
 *\n\
 *  - poly5: Five parameter polynomial [k1, k2, p1, p2, k3] plumb-line model.\n\
 *    Compatible with current Matlab toolbox.  To fill from OpenCV, declare\n\
 *    cv::Mat for distortions with 5 rows, use flag cv::CALIB_FIX_K4 use\n\
 *    cv::calibrateCamera.\n\
 *\n\
 *  - poly8: Eight parameter rational polynomial (i.e.,\n\
 *    CV_CALIB_RATIONAL_MODEL) [k1, k2, p1, p2, k3, k4, k5, k6].\n\
 *\n\
 *  - fisheye: FishEye model [S.Shah, 'Intrinsic Parameter Calibration\n\
 *    Procedure for a (High-Distortion) Fish-eye Lens Camera with Distortion\n\
 *    Model and Accuracy Estimation']. To fill from OpenCV, use\n\
 *    cv::fisheye::calibrate.\n\
 *\n\
 * The length of the coefficients array should be no larger than 8 which is\n\
 * sufficient to hold the poly8 model. If you choose a model that requires\n\
 * fewer coefficients then you only need to specify the required number. Any\n\
 * additional coefficients in the array will be ignored.\n\
 * \n\
 * The focal length and principle point are both in units of pixels.\n\
 * Some cameras may operate at different resolutions, you must specify here\n\
 * the resolution width and height at which the calibration was performed.\n\
 */\n"


void print_camera_cal(camera_cal_t* t, int n)
{
	int i,j;
	const char* strings[] = DISTORION_MODEL_T_STRINGS;

	printf("%d camera_cal:\n", n);

	for(i=0; i<n; i++){
		printf("#%d:\n",i);
		printf("    name:            %s\n", t[i].name);
		printf("    is_default:      %d\n", t[i].is_default);
		printf("    width_pixels:    %d\n", t[i].width_pixels);
		printf("    height_pixels:   %d\n", t[i].height_pixels);
		printf("    focal_length:    %7.2f %7.2f\n", t[i].focal_length[0], t[i].focal_length[1]);
		printf("    principle_point: %7.2f %7.2f\n", t[i].principle_point[0], t[i].principle_point[1]);
		printf("    model:           %s\n", strings[t[i].model]);
		printf("    coefficients:");
		switch(t[i].model){
			case DISTORTION_MODEL_NONE:
				printf("    none\n");
				break;
			case DISTORTION_MODEL_POLY4:
				printf("\n");
				for(j=0;j<8;j++) printf("%8.3f ",t[i].coefficients[j]);
				break;
			case DISTORTION_MODEL_POLY5:
				printf("\n");
				for(j=0;j<8;j++) printf("%8.3f ",t[i].coefficients[j]);
				break;
			case DISTORTION_MODEL_POLY8:
				printf("\n");
				for(j=0;j<8;j++) printf("%8.3f ",t[i].coefficients[j]);
				break;
			case DISTORTION_MODEL_FISHEYE:
				printf("\n");
				for(j=0;j<8;j++) printf("%8.3f ",t[i].coefficients[j]);
				break;
			default:
				break;
		}
		printf("\n");
	}
	return;
}


int read_camera_cal_file(const char* path, camera_cal_t* t, int* n_cams, int max_t);
{
	// vars and defaults
	int i, n;

	// default tracking camera cofficients, average of 10 in-house calibrations
	int default_model = DISTORTION_MODEL_FISHEYE;
	double default_f[2] = {276.0119097, 276.2158578};
	double default_p[2] = {308.7180344, 237.0409997};
	int default_n_coefficients = 4;
	double default_c[4] = {-0.0140246, 0.0263511, -0.0297119, 0.0135339};

	const char* strings[] = DISTORION_MODEL_T_STRINGS;
	const int n_strings = sizeof(strings)/sizeof(strings[0]);


	//sanity checks
	if(t==NULL || n_cams==NULL){
		fprintf(stderr, "ERROR in %s, received NULL pointer\n", __FUNCTION__);
		return -1;
	}

	// check if the file exists and make a new one if not
	int ret = json_make_empty_file_with_header_if_missing(path, CAMERA_CAL_FILE_HEADER);
	if(ret < 0) return -1;
	else if(ret>0) fprintf(stderr, "Created new empty json file: %s\n", path);

	// read the data in
	cJSON* parent = json_read_file(path);
	if(parent==NULL) return -1;

	// file structure is just one big array of apriltag config structures
	cJSON* cal_json_array = json_fetch_array_and_add_if_missing(parent, "camera_calibrations", &n);
	if(n > max_t){
		fprintf(stderr, "ERROR found %d camera calibrations in file but maximum number is set to %d\n", n, max_t);
		return -1;
	}

	// Empty file found, so add two new empty objects to the array.
	// Defaults will be added by json_fetch_xxx helpers next
	if(n == 0){
		cJSON_AddItemToArray(cal_json_array, cJSON_CreateObject());
		n = 1;
		json_set_modified_flag(1); // log that we modified the parent
	}

	// copy out each item in the array
	for(i=0; i<n; i++){
		cJSON* item = cJSON_GetArrayItem(cal_json_array, i);
		json_fetch_string_with_default(		item, "name",			t[i].name, 64, "tracking0");
		json_fetch_int_with_default(		item, "is_default",		&t[i].is_default, 1);
		json_fetch_int_with_default(		item, "width_pixels",	&t[i].width_pixels,  640);
		json_fetch_int_with_default(		item, "height_pixels",	&t[i].height_pixels, 480);
		json_fetch_fixed_vector_with_default(item,"focal_length",	t[i].focal_length,    2, default_f);
		json_fetch_fixed_vector_with_default(item,"principle_point",t[i].principle_point, 2, default_p);

		// length of distortion coefficient array is dynamic based on distortion model
		json_fetch_enum_with_default(		item, "distortion_model",(int*)&t[i].model, strings, n_strings, default_model);
		int c; // number of coefficients found
		json_fetch_dynamic_vector_with_default(item,"coefficients",	t[i].coefficients, &c, 8, default_c, default_n_coefficients);

		// sanity check that enough coefficients were provided
		switch(t[i].model){
			case DISTORTION_MODEL_NONE:
				break;
			case DISTORTION_MODEL_POLY4:
				if(c<4) fprintf(stderr, "ERROR: poly4 distortion model requires >=4 coefficients\n");
				json_set_parse_error_flag(1);
				break;
			case DISTORTION_MODEL_POLY5:
				if(c<5) fprintf(stderr, "ERROR: poly5 distortion model requires >=5 coefficients\n");
				json_set_parse_error_flag(1);
				break;
			case DISTORTION_MODEL_POLY8:
				if(c<8) fprintf(stderr, "ERROR: poly8 distortion model requires >=8 coefficients\n");
				json_set_parse_error_flag(1);
				break;
			case DISTORTION_MODEL_FISHEYE:
				if(c<4) fprintf(stderr, "ERROR: fisheye distortion model requires >=4 coefficients\n");
				json_set_parse_error_flag(1);
				break;
			default:
				fprintf(stderr, "ERROR: unknown distortion model\n");
				break;
		}

	}

	// check if we got any errors in that process
	if(json_get_parse_error_flag()){
		fprintf(stderr, "failed to parse data in %s\n", path);
		cJSON_Delete(parent);
		return -1;
	}

	// write modified data to disk if neccessary
	if(json_get_modified_flag()){
		printf("The JSON camera calibration data was modified during parsing, saving the changes to disk\n");
		json_write_to_file_with_header(path, parent, CAMERA_CAL_FILE_HEADER);
	}
	cJSON_Delete(parent);
	*n_tags = n;
	return 0;
}


int find_camera_cal_in_array(const char* name, camera_cal_t* array, int n, camera_cal_t* out)
{
	int ret = -1; // start assuming we didn't find a match
	int i;
	camera_cal_t* match = NULL;

	// start at beggining of array and check untill we find match
	for(i=0;i<n;i++){
		// skip if name doesn't match
		if(strcmp(array[i].name, name)!=0) continue;

		// if it's non-default then we are done, copy and return
		if(!array[i].is_default){
			memcpy(out, &array[i], sizeof(camera_cal_t));
			return 0;
		}

		// if it's default then save the first default we find so we can copy
		// it later if we don't find a better non-default calibration
		if(array[i].is_default && match!=NULL) match = &array[i];
	}

	// if we got here we reached the end of the array without finding a
	// non-default calibration. If we found a default one copy that one.
	if(match!=NULL){
		memcpy(out, match, sizeof(camera_cal_t));
		ret = 0;
	}

	// now return, ret will be 0 if we found a match
	return ret;
}


////////////////////////////////////////////////////////////////////////////////



void print_extrinsic_conf(extrinsic_t* t, int n)
{
	int i,j;
	const char* loc_strings[] = LOCATION_T_STRINGS;

	for(i=0; i<n_tags; i++){
		printf("#%d:\n",i);
		printf("    parent_name:           %s\n", t[i].parent_name);
		printf("    child_name:            %s\n", t[i].child_name);
		printf("    is_default:      %d\n", t[i].is_default);
		printf("    T_child_wrt_parent:");
		for(j=0;j<3;j++) printf("%7.3f ",t[i].T_child_wrt_parent[j]);
		printf("\n    R_child_to_parent: ");
		for(j=0;j<3;j++) printf("%7.3f ", t[i].R_child_to_parent[0][j]);
		printf("\n                    ");
		for(j=0;j<3;j++) printf("%7.3f ", t[i].R_child_to_parent[1][j]);
		printf("\n                    ");
		for(j=0;j<3;j++) printf("%7.3f ", t[i].R_child_to_parent[2][j]);
		printf("\n");
		printf("    tait_bryan_RPY_deg:");
		for(j=0;j<3;j++) printf("%7.3f ",t[i].tait_bryan_RPY_deg[j]);
	}
	return;
}


int read_extrinsic_conf_file(const char* path, extrinsic_t* t, int* n_confs, int max_t)
{
	// vars and defaults
	int i, n;
	double default_T[3]    = { 0,  0,  0};
	double default_R[3][3] ={{ 0, -1,  0}, \
							 { 1,  0,  0}, \
							 { 0,  0,  1}};
	const char* loc_strings[] = LOCATION_T_STRINGS;
	const int n_loc_strings = sizeof(loc_strings)/sizeof(loc_strings[0]);


	//sanity checks
	if(t==NULL || n_tags==NULL){
		fprintf(stderr, "ERROR in %s, received NULL pointer\n", __FUNCTION__);
		return -1;
	}
	if(max_t<2){
		fprintf(stderr, "ERROR in %s, maximum number of apriltags must be >=2\n", __FUNCTION__);
		return -1;
	}

	// check if the file exists and make a new one if not
	int ret = json_make_empty_file_with_header_if_missing(path, APRILTAG_CONFIG_FILE_HEADER);
	if(ret < 0) return -1;
	else if(ret>0) fprintf(stderr, "Created new empty json file: %s\n", path);

	// read the data in
	cJSON* parent = json_read_file(path);
	if(parent==NULL) return -1;

	// file structure is just one big array of apriltag config structures
	cJSON* apriltag_json = json_fetch_array_and_add_if_missing(parent, "apriltags", &n);
	if(n > max_t){
		fprintf(stderr, "ERROR found %d apriltags in file but maximum number of tags is set to %d\n", n, max_t);
		return -1;
	}

	// Empty file found, so add two new empty objects to the array.
	// Defaults will be added by json_fetch_xxx helpers next
	if(n == 0){
		cJSON_AddItemToArray(apriltag_json, cJSON_CreateObject());
		cJSON_AddItemToArray(apriltag_json, cJSON_CreateObject());
		n = 2;
		json_set_modified_flag(1); // log that we modified the parent
	}

	// copy out each item in the array
	for(i=0; i<n; i++){
		cJSON* item = cJSON_GetArrayItem(apriltag_json, i);
		json_fetch_int_with_default(		item, "tag_id",			&t[i].tag_id, i);
		json_fetch_string_with_default(		item, "name",			t[i].name, 64, "default_name");
		json_fetch_enum_with_default(		item, "location",		(int*)&t[i].location, loc_strings,	n_loc_strings,	0);
		json_fetch_fixed_vector_with_default(item,"T_tag_wrt_fixed",t[i].T_tag_wrt_fixed, 3, default_T);
		json_fetch_fixed_matrix_with_default(item,"R_tag_to_fixed",	&t[i].R_tag_to_fixed[0][0], 3, 3, &default_R[0][0]);
	}

	// check if we got any errors in that process
	if(json_get_parse_error_flag()){
		fprintf(stderr, "failed to parse data in %s\n", path);
		cJSON_Delete(parent);
		return -1;
	}

	// write modified data to disk if neccessary
	if(json_get_modified_flag()){
		printf("The JSON apriltag data was modified during parsing, saving the changes to disk\n");
		json_write_to_file_with_header(path, parent, APRILTAG_CONFIG_FILE_HEADER);
	}
	cJSON_Delete(parent);
	*n_tags = n;
	return 0;
}




void rotation_matrix_to_tait_bryan_xyz_degrees(double R[3][3], double tb[3])
{
	#ifndef RAD_TO_DEG
	#define RAD_TO_DEG (180.0/M_PI)
	#endif

	tb[1] = asin(R[0][2])*RAD_TO_DEG;
	if(fabs(R[0][2])<0.9999999){
		tb[0] = atan2(-R[1][2], R[2][2])*RAD_TO_DEG;
		tb[2] = atan2(-R[0][1], R[0][0])*RAD_TO_DEG;
	}
	else{
		tb[0] = atan2(-R[2][1], R[1][1])*RAD_TO_DEG;
		tb[2] = 0.0
	}
	return;
}

void tait_bryan_xyz_degrees_to_rotation_matrix(double tb[3], double R[3][3])
{
	#ifndef DEG_TO_RAD
	#define DEG_TO_RAD (M_PI/180.0)
	#endif

	const double cx = cos(tb[0]*DEG_TO_RAD);
	const double sx = sin(tb[0]*DEG_TO_RAD);
	const double cy = cos(tb[1]*DEG_TO_RAD);
	const double sy = sin(tb[1]*DEG_TO_RAD);
	const double cz = cos(tb[2]*DEG_TO_RAD);
	const double sz = sin(tb[2]*DEG_TO_RAD);
	const double cxcz = cx * cz;
	const double cxsz = cx * sz;
	const double sxcz = sx * cz;
	const double sxsz = sx * sz;

	R[0][0] =  cy * cz;
	R[0][1] = -cy * sz;
	R[0][2] =  sy;
	R[1][0] =  cxsz + sxcz * sy;
	R[1][1] =  cxcz - sxsz * sy;
	R[1][2] = -sx * cy;
	R[2][0] =  sxsz - cxcz * sy;
	R[2][1] =  sxcz + cxsz * sy;
	R[2][2] =  cx * cy;

	return
}

////////////////////////////////////////////////////////////////////////////////





