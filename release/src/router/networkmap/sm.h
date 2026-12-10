#ifndef __SM_H__
#define __SM_H__

#include <shared.h>

#define SM_DEBUG_FILE	"/tmp/SM_DEBUG"

#define NMP_CONV_TYPE_FILE			"/usr/networkmap/nmp_conv_type.js"
#define NMP_VENDOR_TYPE_FILE		"/usr/networkmap/nmp_vendor_type.js"
#define NMP_BWDPI_TYPE_FILE			"/usr/networkmap/nmp_bwdpi_type.js"


#define SM_DEBUG(fmt, args...) \
	if(f_exists(SM_DEBUG_FILE)) { \
		cprintf(fmt, ## args); \
	}
#if 0
typedef struct _convType convType;
struct _convType {
        unsigned char   type;
        char            *signature;
	unsigned char	base;
};

typedef struct _ac_trans ac_trans;
struct _ac_trans {
	unsigned char		transChar;
	struct _ac_state	*nextState;
	struct _ac_trans	*nextTrans;
};

typedef struct _ac_state ac_state;
struct _ac_state {
	struct _ac_trans	*nextTrans;
	struct _ac_state	*prevState;
	struct _ac_state	*next;
	struct _match_rule	*matchRuleList;
};

typedef struct _match_rule match_rule;
struct _match_rule {
	unsigned char		ID;
	struct _match_rule	*next;
	unsigned char		baseID;
};
#else
typedef struct _convType convType;
struct _convType {
	unsigned char   type;
	char            *keyword;
	unsigned char	os_type;
};
typedef struct _match_rule match_rule;
struct _match_rule {
	convType rule;
	struct _match_rule *next;
};
#endif
match_rule *match_rule_load_file(convType *type, const char *parse_filename);
extern int free_match_rule(match_rule *rule);

unsigned char full_search(match_rule *sm, const char *text, unsigned char *os_type);
unsigned int prefix_search_index(match_rule *sm, const char *text, unsigned char *os_type, unsigned char *type);

#endif
