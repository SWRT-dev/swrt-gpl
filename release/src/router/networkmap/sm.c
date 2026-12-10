/*
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 *
 * Copyright 2019, ASUSTeK Inc.
 * Copyright 2023-2026, SWRTdev.
 * Copyright 2023-2026, paldier <paldier@hotmail.com>.
 * All Rights Reserved.
 *
 */
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <linux/if_packet.h>
#include <stdio.h>
//#include <linux/in.h>
#if !defined(RTCONFIG_MUSL_LIBC) && !defined(MUSL_LIBC)
#include <linux/if_ether.h>
#endif
#include <net/if.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/time.h>
#include <bcmnvram.h>
#include "networkmap.h"

#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdarg.h>
#include <signal.h>
#include <asm/byteorder.h>
#include "iboxcom.h"
#include "../shared/shutils.h"
#ifdef RTCONFIG_NOTIFICATION_CENTER
#include <libnt.h>
#endif
#include <json.h>

unsigned int prefix_search_index(match_rule *sm, const char *text, unsigned char *os_type, unsigned char *type)
{
	int len2;
	size_t len = strlen(text);
	match_rule *rule_pt, *rule_pt2;

	SM_DEBUG("Prefix search index\n");
	SM_DEBUG("text length = %d:%s\n", len, text);

	if(len > 1){
		rule_pt = sm;
		while(rule_pt){
			len2 = (int)strlen(rule_pt->rule.keyword);
			if(!strncmp(text, rule_pt->rule.keyword, len2)){
				*os_type = rule_pt->rule.os_type;
				*type = rule_pt->rule.type;
				return len2;
			}
			rule_pt2 = rule_pt->next;
			rule_pt = rule_pt2;
		}
	}

	SM_DEBUG("text not match!! return 0\n");
	return 0;
}

unsigned char full_search(match_rule *sm, const char *text, unsigned char *os_type)
{
	size_t len = strlen(text);
	match_rule *rule_pt, *rule_pt2;

	SM_DEBUG("Full search\n");
	SM_DEBUG("text length = %d:%s\n", len, text);
	if(len > 1){
		rule_pt = sm;
		while(rule_pt){
			if(strstr(text, rule_pt->rule.keyword)){
				*os_type = rule_pt->rule.os_type;
				return rule_pt->rule.type;
			}
			rule_pt2 = rule_pt->next;
			rule_pt = rule_pt2;
		}
	}
	SM_DEBUG("end search not found pattern!! return 0\n");
	return 0;
}

match_rule *create_match_rule()
{
	return (match_rule *)calloc(sizeof(match_rule), 1);
}

static void match_rule_add_new(match_rule *rule_head, match_rule *rule_new)
{
	if(rule_head){
		match_rule *pt = NULL, *pt2 = NULL;
		pt = rule_head;
		while(pt->next){
			pt2 = pt->next;
			pt = pt2;
		}
		pt->next = rule_new;
	}else
		rule_head = rule_new;
}

match_rule *match_rule_load_file(convType *list, const char *parse_filename)
{
	int lock, data_array_len, i, type = 0, os_type = 0;
	size_t keyword_len;
	char keyword[128] = {0};
	match_rule *rule_head = NULL, *rule_new;
	struct json_object *data_array = NULL, *tmp_obj, *tmp2_obj;

	if(!check_if_file_exist(parse_filename)){
		SM_DEBUG("%s >> parse [%s], file not exist \n", __func__, parse_filename);
		return NULL;
	}
	lock = file_lock("match_rule");
	data_array = json_object_from_file(parse_filename);
	file_unlock(lock);
	if(!data_array){
		SM_DEBUG("%s >> parse [%s], data_array read error, %s \n", __func__, parse_filename, "null");
		return NULL;
	}
	data_array_len = json_object_array_length(data_array);
	SM_DEBUG("%s >> parse [%s], data_array_len = %d\n", __func__, parse_filename, data_array_len);
	if(data_array_len > 0){
		for(i = 0; i < data_array_len; i++){
			memset(keyword, 0, sizeof(keyword));
			tmp_obj = json_object_array_get_idx(data_array, i);
			json_object_object_get_ex(tmp_obj, "keyword", &tmp2_obj);
			if(tmp2_obj)
				snprintf(keyword, sizeof(keyword), "%s", json_object_get_string(tmp2_obj));
			json_object_object_get_ex(tmp_obj, "type", &tmp2_obj);
			if(tmp2_obj)
				type = json_object_get_int(tmp2_obj);
			json_object_object_get_ex(tmp_obj, "os_type", &tmp2_obj);
			if(tmp2_obj)
				os_type = json_object_get_int(tmp2_obj);
			SM_DEBUG("keyword[%d] = %s, type = %d, os_type = %d \n", i, keyword, type, os_type);
			keyword_len = strlen(keyword);
			if(keyword_len){
				rule_new = create_match_rule();
				rule_new->rule.type = type;
				rule_new->rule.os_type = os_type;
				rule_new->rule.keyword = malloc(keyword_len + 2);
				memset(rule_new->rule.keyword, 0, keyword_len + 2);
				strlcpy(rule_new->rule.keyword, keyword, keyword_len + 2);
				rule_new->next = NULL;
				match_rule_add_new(rule_head, rule_new);
			}
		}
	}
	json_object_put(data_array);
	return rule_head;
}

int free_match_rule(match_rule *rule)
{
	match_rule *rule_tmp, *rule_tmp2;

	if(rule){
		rule_tmp = rule;
		while(rule_tmp){
			rule_tmp2 = rule_tmp->next;
			free(rule_tmp->rule.keyword);
			free(rule_tmp);
			rule_tmp = rule_tmp2;
		}
	}
	SM_DEBUG("free match_rule success!\n");
	return 0;
}

