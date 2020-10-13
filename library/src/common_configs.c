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