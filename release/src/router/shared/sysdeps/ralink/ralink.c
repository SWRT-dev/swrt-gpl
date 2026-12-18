#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "shutils.h"
#include "shared.h"
#include <ralink.h>

#if defined(RTCONFIG_MT798X) || defined(RTCONFIG_MT799X)
extern int iface_name_to_vport(const char *iface);
#endif


#if defined(RTCONFIG_AMAS_ETHDETECT)

#if defined(PRTAX57_GO)
#define PORT_UNITS 2
#elif defined(TUFAX4200) || defined(TUFAX6000)
#define PORT_UNITS 6
#elif defined(RTAX59U)
#define PORT_UNITS 4
#elif defined(GS7)
#define PORT_UNITS 1
#else
#define PORT_UNITS 6
#endif
#if defined(RTCONFIG_MT798X)
extern int get_mt7986_mt7531_vport_info(unsigned int vport, unsigned int *link, unsigned int *speed, phy_info *info);
#endif	/* RTCONFIG_MT798X */

//Aimesh RE: vport to eth name
static const char *query_ifname[PORT_UNITS] = { //Aimesh RE
//      L1      L2      L3      L4     WAN1    WAN2   
#if defined(PRTAX57_GO)
//      L1      WAN1    
        "eth0", "eth1"
#elif defined(TUFAX4200) || defined(TUFAX6000)
	"lan5", "lan4", "lan3", "lan2", "lan1", "eth1"
#elif defined(RTAX59U)
        "lan3", "lan2", "lan1", "eth1"	
#elif defined(GS7)
	"eth1"
#else
//      P0      P1      P2      P3      P4      P5
//        NULL,   NULL,   NULL,   NULL,   NULL,   NULL
#error define query_ifname
#endif
};
#endif


struct channel_info {
	unsigned char channel;
	unsigned char bandwidth;
	unsigned char extrach;
};

int wl_get_bw(int unit)
{
	struct iwreq wrq;
	struct channel_info info;

	memset(&info, 0, sizeof(struct channel_info));
	wrq.u.data.length = sizeof(struct channel_info);
	wrq.u.data.pointer = (caddr_t) &info;
	wrq.u.data.flags = ASUS_SUBCMD_GCHANNELINFO;

	if (wl_ioctl(get_staifname(unit), RTPRIV_IOCTL_ASUSCMD, &wrq) < 0) {
		dbg("wl_ioctl failed on %s (%d)\n", __FUNCTION__, __LINE__);
		return -1;
	}

	switch (info.bandwidth) {
		case 0:
			return 20;
			break;
		case 1:
			return 40;
			break;
		case 2:
			return 80;
			break;
		case 3:
			return 160;
			break;
#if defined(RTCONFIG_BW320M)
		case 7:
			return 320;
			break;
#endif
		default:
			break;
	}

	return 20;
}

#ifdef RTCONFIG_AMAS
char *get_pap_bssid(int unit, char bssid_str[])
{
	struct iwreq wrq;
	const char *ifname;
	char data[12];

#if defined(RTCONFIG_MLO) && defined(RTCONFIG_NL80211)
	struct apcli_mlo_info ami;

	get_apcli_mlo_info(APCLI_2G, &ami);
	if (ami.link_status && unit >= 0 && (ami.link_path & (1U << unit))) {	//is mlo interface
		ether_etoa(&ami.link_addr[unit], bssid_str);
		return bssid_str;
	}
#endif
	ifname = get_staifname(unit);

	memset(data, 0x00, sizeof(data));
	wrq.u.data.length = sizeof(data);
	wrq.u.data.pointer = (caddr_t) data;
	wrq.u.data.flags = OID_802_11_BSSID;

	if (wl_ioctl(ifname, RT_PRIV_IOCTL, &wrq) < 0) {
		dbg("errors in getting %s bssid\n", ifname);
		return "";
	}

	ether_etoa(data, bssid_str);
	return bssid_str;
}

/*
 * wl_get_bw_cap(unit, *bwcap)
 *
 * bwcap
 * 	0x01 = 20 MHz
 * 	0x02 = 40 MHz
 * 	0x04 = 80 MHz
 * 	0x08 = 160 MHz
 *
 * 	ex: 5G support 20,40,80
 * 	*bwcap = 0x01 | 0x02 | 0x04
 */
int wl_get_bw_cap(int unit, int *bwcap)
{
	if (bwcap == NULL)
		return -1;
	if (unit == 0)
		*bwcap = 0x01 | 0x02;		/* 40MHz */
	else if (unit == 1) {
		*bwcap = 0x01 | 0x02 | 0x04;	/* 80MHz */
#if defined(RTCONFIG_BW160M)
		*bwcap |= 0x08;
#endif
	}
	else if (unit == 2) {
		*bwcap = 0x01 | 0x02 | 0x04;	/* 80MHz */
#if defined(RTCONFIG_BW160M)
		*bwcap |= 0x08;
#endif
#if defined(RTCONFIG_BW320M)
		*bwcap |= 0x10;
#endif
	}
	else
		return -1;

	return 0;
}

int wl_set_ch_bw(const char *ifname, int channel, int bw, int nctrlsb)
{
#if defined(RTCONFIG_NL80211)
	int band = get_wifi_unit(ifname);

	if ((band == WL_5G_BAND
#if defined(RTCONFIG_HAS_5G_2)
	  || band == WL_5G_2_BAND
#endif
	    ) && get_dfs_cac_status(ifname)) {
		//dbg("%s: skip... because band(%d) is during CAC\n", __func__, band);
		return -1;
	}
	doSystem("mwctl phy phy%d set channel num=%d bw=%d", band, channel, bw);
#else /* !RTCONFIG_NL80211 */
	if (set_bw_nctrlsb(ifname, bw, nctrlsb) < 0) {
		dbg("set %s bw (%d) or nctrlsb (%d) failed", ifname, bw, nctrlsb);
		return -1;
	}

	if (set_channel(ifname, channel) < 0) {
		dbg("set %s channel (%d) failed", ifname, channel);
		return -1;
	}
#endif /* RTCONFIG_NL80211 */

	return 0;
}

void sync_control_channel(int unit, int channel, int bw, int nctrlsb)
{
	char ifname[IFNAMSIZ];
	int ret __attribute__ ((unused));

	if (unit < 0 || unit >= MAX_NR_WL_IF)
		return;

	__get_wlifname(unit, 0, ifname);
	ret = wl_set_ch_bw(ifname, channel, bw, nctrlsb);
}

void get_control_channel(int unit, int *channel, int *bw, int *nctrlsb)
{
	char ifname[IFNAMSIZ];
	int ret __attribute__ ((unused));

	if (unit < 0 || unit >= MAX_NR_WL_IF)
		return;
	if (channel == NULL || bw == NULL || nctrlsb == NULL)
		return;

	__get_wlifname(unit, 0, ifname);

	ret = get_channel_info(ifname, channel, bw, nctrlsb);
}

int get_psta_status(int unit)
{
#if defined(RTCONFIG_SWRTMESH) || defined(RTCONFIG_NL80211)
	int ret;
	const char *sta;

	sta = get_staifname(unit);
	ret = chk_assoc(sta);
	if (ret < 0) return WLC_STATE_STOPPED;
	if (ret > 0) return WLC_STATE_CONNECTED;
	return ret;
#else
	const char *ifname;
	char data[32];
	struct iwreq wrq;
	int status;

	ifname = get_staifname(unit);

	memset(data, 0x00, sizeof(data));
	wrq.u.data.length = sizeof(data);
	wrq.u.data.pointer = (caddr_t) data;
	wrq.u.data.flags = ASUS_SUBCMD_CONN_STATUS;

	if (wl_ioctl(ifname, RTPRIV_IOCTL_ASUSCMD, &wrq) < 0) {
		dbg("errors in getting %s CONN_STATUS result\n", ifname);
		return -1;
	}

	status = *(int*)wrq.u.data.pointer;

	if (status == 6)        // APCLI_CTRL_CONNECTED
		return WLC_STATE_CONNECTED;
	else if (status == 4)   // APCLI_CTRL_ASSOC
		return WLC_STATE_CONNECTING;

	return WLC_STATE_INITIALIZING;
#endif
}

enum {
    VSIE_BEACON = 0x1,
    VSIE_PROBE_REQ = 0x2,
    VSIE_PROBE_RESP = 0x4,
    VSIE_ASSOC_REQ = 0x8,
    VSIE_ASSOC_RESP = 0x10,
    VSIE_AUTH_REQ = 0x20,
    VSIE_AUTH_RESP = 0x40
};

void vsie_operation(int unit, int subunit, int flag, int opt, char *hexdata)
{
	struct iwreq wrq;
	char cmd_data[512], ifname[16];

	int len = 0;

	len = 3 + strlen(hexdata)/2;    /* 3 is oui's len */

	__get_wlifname(unit, subunit, ifname);

	snprintf(cmd_data, sizeof(cmd_data), "vie_op=%d-frm_map:%d-oui:%02X%02X%02X-length:%d-ctnt:%s",
		opt, flag, (uint8_t)OUI_ASUS[0], (uint8_t)OUI_ASUS[1], (uint8_t)OUI_ASUS[2], len, hexdata);

#if defined(RTCONFIG_NL80211)
	eval(IWPRIV, ifname, "set", cmd_data);
#else
	wrq.u.data.length = strlen(cmd_data) + 1;
	wrq.u.data.pointer = cmd_data;
	wrq.u.data.flags = 0;

        if (wl_ioctl(ifname, RTPRIV_IOCTL_SET, &wrq) < 0)
                dbg("wl_ioctl failed on %s (%d)\n", __FUNCTION__, __LINE__);
#endif

    return;
}

/**
 * @brief add beacon vise by unit and subunit
 *
 * @param unit band index
 * @param subunit mssid index
 * @param hexdata vise string
 */
void add_beacon_vsie_by_unit(int unit, int subunit, char *hexdata)
{
    vsie_operation(unit, subunit, VSIE_BEACON | VSIE_PROBE_RESP, 1, hexdata);
}

/**
 * @brief add guest vsie
 *
 * @param hexdata vsie string
 */
void add_beacon_vsie_guest(char *hexdata)
{
    int unit = 0, subunit = 0;
    char word[100], *next;

    foreach (word, nvram_safe_get("wl_ifnames"), next) {
        if (nvram_get_int("re_mode") == 1)  // RE
            subunit = 3;
        else  // CAP/Router
            subunit = 2;
        for (; subunit <= num_of_mssid_support(unit); subunit++) {
            char ifname[16];
            __get_wlifname(unit, subunit, ifname);
            if ((is_intf_up(ifname) != -1)  // interface exist
#if defined(RTCONFIG_MLO)
                && !is_mlo_dwb_mssid(ifname)
                && !is_compatible_network(ifname)
#endif
                )
                vsie_operation(unit, subunit, VSIE_BEACON | VSIE_PROBE_RESP, 1, hexdata);
       }
        unit++;
    }
}

void add_beacon_vsie(char *hexdata)
{
#ifdef RTCONFIG_BHCOST_OPT
    int unit = 0;
    char word[100], *next;
#ifdef RTCONFIG_MLO
    int subunit=0;
    char iotFhIfname[32] = {0};
#endif

    foreach (word, nvram_safe_get("wl_ifnames"), next) {
    	vsie_operation(unit, 0, VSIE_BEACON | VSIE_PROBE_RESP, 1, hexdata);
        unit++;
    }

#ifdef RTCONFIG_MLO
    if(get_compatible_network(-1, iotFhIfname, sizeof(iotFhIfname)) != NULL)
    {
        foreach (word, iotFhIfname, next) {
            unit = subunit = -1;
            sscanf(word, "wl%d.%d", &unit, &subunit);
            if(subunit > 0)
                vsie_operation(unit, subunit, VSIE_BEACON | VSIE_PROBE_RESP, 1, hexdata);
        }
    }
#endif
#else
    vsie_operation(0, 0, VSIE_BEACON | VSIE_PROBE_RESP, 1, hexdata);
#endif
}

/**
 * @brief remove beacon vsie by unit and subunit
 *
 * @param unit band index
 * @param subunit mssid index
 * @param hexdata vsie string
 */
void del_beacon_vsie_by_unit(int unit, int subunit, char *hexdata)
{
	vsie_operation(unit, subunit, VSIE_BEACON | VSIE_PROBE_RESP, 3, hexdata);
}

/**
 * @brief remove guest beacon vsie
 *
 * @param hexdata vsie string
 */
void del_beacon_vsie_guest(char *hexdata)
{
    int unit = 0, subunit = 0;
    char word[100], *next;

    foreach (word, nvram_safe_get("wl_ifnames"), next) {
        if (nvram_get_int("re_mode") == 1)  // RE
            subunit = 3;
        else  // CAP/Router
            subunit = 2;
        for (; subunit <= num_of_mssid_support(unit); subunit++) {
            char ifname[16];
            __get_wlifname(unit, subunit, ifname);
            if ((is_intf_up(ifname) != -1)  // interface exist
#if defined(RTCONFIG_MLO)
                && !is_mlo_dwb_mssid(nvram_safe_get(buf))
                && !is_compatible_network(nvram_safe_get(buf))
#endif
                )
                vsie_operation(unit, subunit, VSIE_BEACON | VSIE_PROBE_RESP, 3, hexdata);
        }
        unit++;
    }
}

void del_beacon_vsie(char *hexdata)
{
#ifdef RTCONFIG_BHCOST_OPT
    int unit = 0;
    char word[100], *next;
#ifdef RTCONFIG_MLO
    int subunit=0;
    char iotFhIfname[32] = {0};
#endif

    foreach (word, nvram_safe_get("wl_ifnames"), next) {
    	vsie_operation(unit, 0, VSIE_BEACON | VSIE_PROBE_RESP, 3, hexdata);
        unit++;
    }
#ifdef RTCONFIG_MLO
    if(get_compatible_network(-1, iotFhIfname, sizeof(iotFhIfname)) != NULL)
    {
        foreach (word, iotFhIfname, next) {
            unit = subunit = -1;
            sscanf(word, "wl%d.%d", &unit, &subunit);
            if(subunit > 0)
                vsie_operation(unit, subunit, VSIE_BEACON | VSIE_PROBE_RESP, 3, hexdata);
        }
    }
#endif
#else
    vsie_operation(0, 0, VSIE_BEACON | VSIE_PROBE_RESP, 3, hexdata);
#endif
}

void add_probe_req_vsie(char *hexdata)
{
    vsie_operation(0, 0, VSIE_PROBE_REQ, 1, hexdata);
}

void del_probe_req_vsie(char *hexdata)
{
    vsie_operation(0, 0, VSIE_PROBE_REQ, 3, hexdata);
}

void wait_connection_finished(int band)
{
    int wait_time = 0;
    int conn_stat = 0;
    int wlc_conn_time = nvram_get_int("wlc_conn_time") ?: 10;

    while (wait_time++ < wlc_conn_time) {
        conn_stat = get_psta_status(band);
        if (conn_stat == WLC_STATE_CONNECTED) break;
        sleep(1);
    }
}

#ifdef RTCONFIG_BHCOST_OPT
#ifdef RTCONFIG_AMAS_ETHDETECT
unsigned int get_uplinkports_linkrate(char *ifname)
{
        unsigned int link_rate = 0;
        int connect=0 ,speed=0;
        int vport = 0;

        for (vport = 0; vport < PORT_UNITS; vport++) 
	{
                if (vport >= ARRAY_SIZE(query_ifname)) {
                        dbg("%s: don't know vport %d\n", __func__, vport);
                        return 0;
                }
                if (query_ifname[vport] != NULL && strstr(query_ifname[vport],ifname)) 
		{
#if defined(RTCONFIG_MT798X) || defined(RTCONFIG_MT799X)
#if defined(RTCONFIG_MT799X)
			get_mt7988_vport_info(iface_name_to_vport(ifname), &connect, &speed, NULL);
#else
			get_mt7986_mt7531_vport_info(iface_name_to_vport(ifname), &connect, &speed, NULL);
#endif
			if(connect)
			{	
				link_rate=speed;
				break;
			}
#else
#error port status and linkrate
#endif			
                }
        }
        return link_rate;
}
/**
 * @brief Get the uplinkports status
 *
 * @param ifname ethernet uplink ifname
 * @return int connnected(1) or not(0)
 */

int get_uplinkports_status(char *ifname)
{
        int vport = 0;
        int connect=0 ,speed=0;
        for (vport = 0; vport < PORT_UNITS; vport++) {
                if (vport >= ARRAY_SIZE(query_ifname)) {
                        dbg("%s: don't know vport %d\n", __func__, vport);
                        return 0;
                }
                if (query_ifname[vport] != NULL && strstr(query_ifname[vport],ifname)) 
		{
#if defined(RTCONFIG_MT798X) || defined(RTCONFIG_MT799X)
#if defined(RTCONFIG_MT799X)
			get_mt7988_vport_info(iface_name_to_vport(ifname), &connect, &speed, NULL);
#else
			get_mt7986_mt7531_vport_info(iface_name_to_vport(ifname), &connect, &speed, NULL);
#endif
			if(connect)
				return 1;
#else
#error port status and linkrate
#endif			
                }
        }
        return 0;
}
#else
unsigned int get_uplinkports_linkrate(char *ifname)
{
	int speed;
	char *eth=NULL;
	speed=0;
	eth=nvram_safe_get("eth_ifnames");
	if(eth && strstr(eth,ifname))
		speed = rtkswitch_WanPort_phySpeed();
	return speed;
}

/**
 * @brief Get the uplinkports status
 *
 * @param ifname ethernet uplink ifname
 * @return int connnected(1) or not(0)
 */
int get_uplinkports_status(char *ifname)
{
        int wan_unit = wan_primary_ifunit();

        return get_wanports_status(wan_unit);
}
#endif  /* RTCONFIG_AMAS_ETHDETECT */
#endif	/* RTCONFIG_BHCOST_OPT */
#endif 

int get_wlan_service_status(int bssidx, int vifidx)
{
    if (nvram_get_int("wlready") == 0) return -1;

    char *ifname = NULL;
    char tmp[128] = {0}, prefix[] = "wlXXXXXXXXXX_";
    char wl_radio[] = "wlXXXX_radio";

    snprintf(wl_radio, sizeof(wl_radio), "wl%d_radio", bssidx);
    if (nvram_get_int(wl_radio) == 0)
        return -2;

    if (vifidx > 0)
        snprintf(prefix, sizeof(prefix), "wl%d.%d_", bssidx, vifidx);
    else
        snprintf(prefix, sizeof(prefix), "wl%d_", bssidx);

    ifname = nvram_safe_get(strcat_r(prefix, "ifname", tmp));

#if defined(RTCONFIG_NL80211)
	return get_no_bcn(ifname) ? 0 : 1;
#else
    if (is_intf_up(ifname) > 0) return get_radio(bssidx, vifidx);

    return 0;
#endif
}

void set_wlan_service_status(int bssidx, int vifidx, int enabled)
{
    if (nvram_get_int("wlready") == 0) return;
	int r;
    char *ifname = NULL;
    char tmp[128] = {0}, prefix[] = "wlXXXXXXXXXX_";
    char wl_radio[] = "wlXXXX_radio";

    snprintf(wl_radio, sizeof(wl_radio), "wl%d_radio", bssidx);
    if (nvram_get_int(wl_radio) == 0)
        return;

    if (vifidx > 0){
        r = snprintf(prefix, sizeof(prefix), "wl%d.%d_", bssidx, vifidx);
    }else{
        r = snprintf(prefix, sizeof(prefix), "wl%d_", bssidx);
	}
	if(unlikely(r < 0))
		dbg("snprintf failed\n");
    ifname = nvram_safe_get(strcat_r(prefix, "ifname", tmp));
#if defined(RTCONFIG_NL80211)
	set_no_bcn(ifname, enabled ? 0 : 1);
#else
    if (!enabled && bssidx)
        doSystem("iwpriv %s set DfsCacClean=1", ifname);
    eval("ifconfig", ifname, enabled? "up":"down");
#endif
}

#if defined(RTCONFIG_MLO)
char *get_mld_mac_by_sta(char *ap_ifname, char *sta_mac, char *mld_mac, int mld_mac_len)
{
	//TODO
	return mld_mac;
}
/**
 * @brief add guest vsie
 *
 * @param hexdata vsie string
 */
void add_beacon_vsie_dwb(char *hexdata)
{
	int dwb_band = nvram_get_int("dwb_band");
	int subunit = nvram_get_int("mlo_dwb_mssid_subunit");
	if(subunit == 0)
		return;
	add_beacon_vsie_by_unit(dwb_band, subunit, hexdata);
}

void del_beacon_vsie_dwb(char *hexdata)
{
	int dwb_band = nvram_get_int("dwb_band");
	int subunit = nvram_get_int("mlo_dwb_mssid_subunit");
	if(subunit == 0)
		return;
	del_beacon_vsie_by_unit(dwb_band, subunit, hexdata);
}
#endif

#ifdef RTCONFIG_CFGSYNC
void update_macfilter_relist(void)
{
	char tmp[128], prefix[] = "wlXXXXXXXXXX_";
	char word[256], *next;
	char mac2g[32], mac5g[32], *next_mac;
	int unit = 0;
	char *wlif_name = NULL;
	char *nv, *nvp, *b;
	char *reMac, *maclist2g, *maclist5g, *timestamp;
	char stamac2g[18] = {0};
	char stamac5g[18] = {0};

	if (is_cfg_relist_exist())
	{
#ifdef RTCONFIG_AMAS
		if (nvram_get_int("re_mode") == 1) {
			nv = nvp = get_cfg_relist(0);
			if (nv) {
				while ((b = strsep(&nvp, "<")) != NULL) {
					if ((vstrsep(b, ">", &reMac, &maclist2g, &maclist5g, &timestamp) != 4))
						continue;
					/* first mac for sta 2g of dut */
					foreach_44 (mac2g, maclist2g, next_mac)
						break;
					/* first mac for sta 5g of dut */
					foreach_44 (mac5g, maclist5g, next_mac)
						break;

					if (strcmp(reMac, get_lan_hwaddr()) == 0) {
						snprintf(stamac2g, sizeof(stamac2g), "%s", mac2g);
						dbg("dut 2g sta (%s)\n", stamac2g);
						snprintf(stamac5g, sizeof(stamac5g), "%s", mac5g);
						dbg("dut 5g sta (%s)\n", stamac5g);
						break;
					}
				}
				free(nv);
			}
		}
#endif

		foreach (word, nvram_safe_get("wl_ifnames"), next) {
			SKIP_ABSENT_BAND_AND_INC_UNIT(unit);

#ifdef RTCONFIG_AMAS
			if (nvram_get_int("re_mode") == 1)
				snprintf(prefix, sizeof(prefix), "wl%d.1_", unit);
			else
#endif
				snprintf(prefix, sizeof(prefix), "wl%d_", unit);

			wlif_name = nvram_safe_get(strcat_r(prefix, "ifname", tmp));

			if (nvram_match(strcat_r(prefix, "macmode", tmp), "allow")) {
				nv = nvp = get_cfg_relist(0);
				if (nv) {
					while ((b = strsep(&nvp, "<")) != NULL) {
						if ((vstrsep(b, ">", &reMac, &maclist2g, &maclist5g, &timestamp) != 4))
							continue;

						if (strcmp(reMac, get_lan_hwaddr()) == 0)
							continue;

						if (unit == 0) {
							foreach_44 (mac2g, maclist2g, next_mac) {
								if (check_re_in_macfilter(unit, mac2g))
									continue;
								dbg("relist sta (%s) in %s\n", mac2g, wlif_name);
								set_acl_entry(wlif_name, mac2g);
							}
						}
						else
						{
							foreach_44 (mac5g, maclist5g, next_mac) {
								if (check_re_in_macfilter(unit, mac5g))
									continue;
								dbg("relist sta (%s) in %s\n", mac5g, wlif_name);
								set_acl_entry(wlif_name, mac5g);
							}
						}
					}
					free(nv);
				}
			}

			unit++;
		}
	}
}
#endif

#ifdef RTCONFIG_NEW_PHYMAP
extern int get_trunk_port_mapping(int trunk_port_value)
{
	return trunk_port_value;
}

#if defined(RTCONFIG_RALINK_MT7621)
void mt7621_get_phy_port_mapping(phy_port_mapping *port_mapping);
#endif
#if defined(RTCONFIG_MT798X)
void mt798x_get_phy_port_mapping(phy_port_mapping *port_mapping);
#endif
#if defined(RTCONFIG_MT799X)
void mt799x_get_phy_port_mapping(phy_port_mapping *port_mapping);
#endif

/* phy port related start */
void get_phy_port_mapping(phy_port_mapping *port_mapping)
{
#if defined(RTCONFIG_RALINK_MT7621)
	mt7621_get_phy_port_mapping(port_mapping);
#elif defined(RTCONFIG_MT799X)
	mt799x_get_phy_port_mapping(port_mapping);
#else // RTCONFIG_MT798X
	mt798x_get_phy_port_mapping(port_mapping);
#endif
}
#endif

#if !defined(RTCONFIG_WLMODULE_MT7915D_AP) && !defined(RTCONFIG_MT798X) && !defined(RTCONFIG_MT799X)
int MCSMappingRateTable[] =
	{2,  4,   11,  22, // CCK
	12, 18,   24,  36, 48, 72, 96, 108, // OFDM
	13, 26,   39,  52,  78, 104, 117, 130, 26,  52,  78, 104, 156, 208, 234, 260, // 20MHz, 800ns GI, MCS: 0 ~ 15
	39, 78,  117, 156, 234, 312, 351, 390,										  // 20MHz, 800ns GI, MCS: 16 ~ 23
	27, 54,   81, 108, 162, 216, 243, 270, 54, 108, 162, 216, 324, 432, 486, 540, // 40MHz, 800ns GI, MCS: 0 ~ 15
	81, 162, 243, 324, 486, 648, 729, 810,										  // 40MHz, 800ns GI, MCS: 16 ~ 23
	14, 29,   43,  57,  87, 115, 130, 144, 29, 59,   87, 115, 173, 230, 260, 288, // 20MHz, 400ns GI, MCS: 0 ~ 15
	43, 87,  130, 173, 260, 317, 390, 433,										  // 20MHz, 400ns GI, MCS: 16 ~ 23
	30, 60,   90, 120, 180, 240, 270, 300, 60, 120, 180, 240, 360, 480, 540, 600, // 40MHz, 400ns GI, MCS: 0 ~ 15
	90, 180, 270, 360, 540, 720, 810, 900,
	13, 26,   39,  52,  78, 104, 117, 130, 156, /* 11ac: 20Mhz, 800ns GI, MCS: 0~8 */
	27, 54,   81, 108, 162, 216, 243, 270, 324, 360, /*11ac: 40Mhz, 800ns GI, MCS: 0~9 */
	59, 117, 176, 234, 351, 468, 527, 585, 702, 780, /*11ac: 80Mhz, 800ns GI, MCS: 0~9 */
	14, 29,   43,  57,  87, 115, 130, 144, 173, /* 11ac: 20Mhz, 400ns GI, MCS: 0~8 */
	30, 60,   90, 120, 180, 240, 270, 300, 360, 400, /*11ac: 40Mhz, 400ns GI, MCS: 0~9 */
	65, 130, 195, 260, 390, 520, 585, 650, 780, 867 /*11ac: 80Mhz, 400ns GI, MCS: 0~9 */
	};

int MCSMappingRateTable_5G[] = {
	2,  4, 11, 22, 12,  18,  24,  36, 48,  72,  96, 108, 109, 110, 111, 112,/* CCK and OFDM */
	13, 26, 39, 52, 78, 104, 117, 130, 26,  52,  78, 104, 156, 208, 234, 260,
	39, 78, 117, 156, 234, 312, 351, 390, /* BW 20, 800ns GI, MCS 0~23 */
	27, 54, 81, 108, 162, 216, 243, 270, 54, 108, 162, 216, 324, 432, 486, 540,
	81, 162, 243, 324, 486, 648, 729, 810, /* BW 40, 800ns GI, MCS 0~23 */
	14, 29, 43, 57, 87, 115, 130, 144, 29, 59,   87, 115, 173, 230, 260, 288,
	43, 87, 130, 173, 260, 317, 390, 433, /* BW 20, 400ns GI, MCS 0~23 */
	30, 60, 90, 120, 180, 240, 270, 300, 60, 120, 180, 240, 360, 480, 540, 600,
	90, 180, 270, 360, 540, 720, 810, 900, /* BW 40, 400ns GI, MCS 0~23 */

	/*for 11ac:20 Mhz 800ns GI*/
	6,  13, 19, 26,  39,  52,  58,  65,  78,  0,     /*1ss mcs 0~8*/
	13, 26, 39, 52,  78,  104, 117, 130, 156, 0,     /*2ss mcs 0~8*/
	19, 39, 58, 78,  117, 156, 175, 195, 234, 260,   /*3ss mcs 0~9*/
	26, 52, 78, 104, 156, 208, 234, 260, 312, 0,     /*4ss mcs 0~8*/

	/*for 11ac:40 Mhz 800ns GI*/
	13,	27,	40,	54,	 81,  108, 121, 135, 162, 180,   /*1ss mcs 0~9*/
	27,	54,	81,	108, 162, 216, 243, 270, 324, 360,   /*2ss mcs 0~9*/
	40,	81,	121, 162, 243, 324, 364, 405, 486, 540,  /*3ss mcs 0~9*/
	54,	108, 162, 216, 324, 432, 486, 540, 648, 720, /*4ss mcs 0~9*/

	/*for 11ac:80 Mhz 800ns GI*/
	29,	58,	87,	117, 175, 234, 263, 292, 351, 390,   /*1ss mcs 0~9*/
	58,	117, 175, 243, 351, 468, 526, 585, 702, 780, /*2ss mcs 0~9*/
	87,	175, 263, 351, 526, 702, 0,	877, 1053, 1170, /*3ss mcs 0~9*/
	117, 234, 351, 468, 702, 936, 1053, 1170, 1404, 1560, /*4ss mcs 0~9*/

	/*for 11ac:160 Mhz 800ns GI*/
	58,	117, 175, 234, 351, 468, 526, 585, 702, 780, /*1ss mcs 0~9*/
	117, 234, 351, 468, 702, 936, 1053, 1170, 1404, 1560, /*2ss mcs 0~9*/
	175, 351, 526, 702, 1053, 1404, 1579, 1755, 2160, 0, /*3ss mcs 0~8*/
	234, 468, 702, 936, 1404, 1872, 2106, 2340, 2808, 3120, /*4ss mcs 0~9*/

	/*for 11ac:20 Mhz 400ns GI*/
	7,	14,	21,	28,  43,  57,   65,	 72,  86,  0,    /*1ss mcs 0~8*/
	14,	28,	43,	57,	 86,  115,  130, 144, 173, 0,    /*2ss mcs 0~8*/
	21,	43,	65,	86,	 130, 173,  195, 216, 260, 288,  /*3ss mcs 0~9*/
	28,	57,	86,	115, 173, 231,  260, 288, 346, 0,    /*4ss mcs 0~8*/

	/*for 11ac:40 Mhz 400ns GI*/
	15,	30,	45,	60,	 90,  120,  135, 150, 180, 200,  /*1ss mcs 0~9*/
	30,	60,	90,	120, 180, 240,  270, 300, 360, 400,  /*2ss mcs 0~9*/
	45,	90,	135, 180, 270, 360,  405, 450, 540, 600, /*3ss mcs 0~9*/
	60,	120, 180, 240, 360, 480,  540, 600, 720, 800, /*4ss mcs 0~9*/

	/*for 11ac:80 Mhz 400ns GI*/
	32,	65,	97,	130, 195, 260,  292, 325, 390, 433,  /*1ss mcs 0~9*/
	65,	130, 195, 260, 390, 520,  585, 650, 780, 866, /*2ss mcs 0~9*/
	97,	195, 292, 390, 585, 780,  0,	 975, 1170, 1300, /*3ss mcs 0~9*/
	130, 260, 390, 520, 780, 1040,	1170, 1300, 1560, 1733, /*4ss mcs 0~9*/

	/*for 11ac:160 Mhz 400ns GI*/
	65,	130, 195, 260, 390, 520,  585, 650, 780, 866, /*1ss mcs 0~9*/
	130, 260, 390, 520, 780, 1040,	1170, 1300, 1560, 1733, /*2ss mcs 0~9*/
	195, 390, 585, 780, 1170, 1560,	1755, 1950, 2340, 0, /*3ss mcs 0~8*/
	260, 520, 780, 1040, 1560, 2080,	2340, 2600, 3120, 3466, /*4ss mcs 0~9*/

	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
	20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37
}; /* 3*3 */

#elif defined(RTCONFIG_WLMODULE_MT7915D_AP) || defined(RTCONFIG_MT798X) || defined(RTCONFIG_MT799X)
int MCSMappingRateTable[] = {
	2,  4, 11, 22, 12,  18,  24,  36, 48,  72,  96, 108, 109, 110, 111, 112,/* CCK and OFDM */
	13, 26, 39, 52, 78, 104, 117, 130, 26,  52,  78, 104, 156, 208, 234, 260,
	39, 78, 117, 156, 234, 312, 351, 390, /* BW 20, 800ns GI, MCS 0~23 */
	27, 54, 81, 108, 162, 216, 243, 270, 54, 108, 162, 216, 324, 432, 486, 540,
	81, 162, 243, 324, 486, 648, 729, 810, /* BW 40, 800ns GI, MCS 0~23 */
	14, 29, 43, 57, 87, 115, 130, 144, 29, 59,   87, 115, 173, 230, 260, 288,
	43, 87, 130, 173, 260, 317, 390, 433, /* BW 20, 400ns GI, MCS 0~23 */
	30, 60, 90, 120, 180, 240, 270, 300, 60, 120, 180, 240, 360, 480, 540, 600,
	90, 180, 270, 360, 540, 720, 810, 900, /* BW 40, 400ns GI, MCS 0~23 */

	/*for 11ac:20 Mhz 800ns GI*/
	6,  13, 19, 26,  39,  52,  58,  65,  78,  90,     /*1ss mcs 0~8*/
	13, 26, 39, 52,  78,  104, 117, 130, 156, 180,     /*2ss mcs 0~8*/
	19, 39, 58, 78,  117, 156, 175, 195, 234, 260,   /*3ss mcs 0~9*/
	26, 52, 78, 104, 156, 208, 234, 260, 312, 360,     /*4ss mcs 0~8*/

	/*for 11ac:40 Mhz 800ns GI*/
	13,	27,	40,	54,	 81,  108, 121, 135, 162, 180,   /*1ss mcs 0~9*/
	27,	54,	81,	108, 162, 216, 243, 270, 324, 360,   /*2ss mcs 0~9*/
	40,	81,	121, 162, 243, 324, 364, 405, 486, 540,  /*3ss mcs 0~9*/
	54,	108, 162, 216, 324, 432, 486, 540, 648, 720, /*4ss mcs 0~9*/

	/*for 11ac:80 Mhz 800ns GI*/
	29,	58,	87,	117, 175, 234, 263, 292, 351, 390,   /*1ss mcs 0~9*/
	58,	117, 175, 243, 351, 468, 526, 585, 702, 780, /*2ss mcs 0~9*/
	87,	175, 263, 351, 526, 702, 0,	877, 1053, 1170, /*3ss mcs 0~9*/
	117, 234, 351, 468, 702, 936, 1053, 1170, 1404, 1560, /*4ss mcs 0~9*/

	/*for 11ac:160 Mhz 800ns GI*/
	58,	117, 175, 234, 351, 468, 526, 585, 702, 780, /*1ss mcs 0~9*/
	117, 234, 351, 468, 702, 936, 1053, 1170, 1404, 1560, /*2ss mcs 0~9*/
	175, 351, 526, 702, 1053, 1404, 1579, 1755, 2160, 0, /*3ss mcs 0~8*/
	234, 468, 702, 936, 1404, 1872, 2106, 2340, 2808, 3120, /*4ss mcs 0~9*/

	/*for 11ac:20 Mhz 400ns GI*/
	7,	14,	21,	28,  43,  57,   65,	 72,  86,  100,    /*1ss mcs 0~8*/
	14,	28,	43,	57,	 86,  115,  130, 144, 173, 200,    /*2ss mcs 0~8*/
	21,	43,	65,	86,	 130, 173,  195, 216, 260, 288,  /*3ss mcs 0~9*/
	28,	57,	86,	115, 173, 231,  260, 288, 346, 400,    /*4ss mcs 0~8*/

	/*for 11ac:40 Mhz 400ns GI*/
	15,	30,	45,	60,	 90,  120,  135, 150, 180, 200,  /*1ss mcs 0~9*/
	30,	60,	90,	120, 180, 240,  270, 300, 360, 400,  /*2ss mcs 0~9*/
	45,	90,	135, 180, 270, 360,  405, 450, 540, 600, /*3ss mcs 0~9*/
	60,	120, 180, 240, 360, 480,  540, 600, 720, 800, /*4ss mcs 0~9*/

	/*for 11ac:80 Mhz 400ns GI*/
	32,	65,	97,	130, 195, 260,  292, 325, 390, 433,  /*1ss mcs 0~9*/
	65,	130, 195, 260, 390, 520,  585, 650, 780, 866, /*2ss mcs 0~9*/
	97,	195, 292, 390, 585, 780,  0,	 975, 1170, 1300, /*3ss mcs 0~9*/
	130, 260, 390, 520, 780, 1040,	1170, 1300, 1560, 1733, /*4ss mcs 0~9*/

	/*for 11ac:160 Mhz 400ns GI*/
	65,	130, 195, 260, 390, 520,  585, 650, 780, 866, /*1ss mcs 0~9*/
	130, 260, 390, 520, 780, 1040,	1170, 1300, 1560, 1733, /*2ss mcs 0~9*/
	195, 390, 585, 780, 1170, 1560,	1755, 1950, 2340, 0, /*3ss mcs 0~8*/
	260, 520, 780, 1040, 1560, 2080,	2340, 2600, 3120, 3466, /*4ss mcs 0~9*/

	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
	20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37
}; /* 3*3 */
#endif

#define MAX_NUM_HE_BANDWIDTHS 4
#define MAX_NUM_HE_SPATIAL_STREAMS 4
#define MAX_NUM_HE_MCS_ENTRIES 12
unsigned short he_mcs_phyrate_mapping_table[MAX_NUM_HE_BANDWIDTHS][MAX_NUM_HE_SPATIAL_STREAMS][MAX_NUM_HE_MCS_ENTRIES] = {
	{ /*20 Mhz*/
		/* 1 SS */
		{
			/* DCM 0*/
			 8, 17, 25, 34, 51, 68, 77, 86, 103, 114, 129, 143
		},
		/* 2 SS */
		{
			/* DCM 0 */
			 17, 34, 51, 68, 103, 137, 154, 172, 206, 229, 258, 286
		},
		/* 3 SS */
		{
			/* DCM 0 */
			 25, 51, 77, 103, 154, 206, 232, 258, 309, 344, 387, 430
		},
		/* 4 SS */
		{
			/* DCM 0 */
			 34, 68, 103, 137, 206, 275, 309, 344, 412, 458, 516, 573
		}
	},
	{ /*40 Mhz*/
		/* 1 SS */
		{
			/* DCM 0*/
			 17, 34, 51, 68, 103, 137, 154, 172, 206, 229, 258, 286
		},
		/* 2 SS */
		{
			/* DCM 0 */
			 34, 68, 103, 137, 206, 275, 309, 344, 412, 458, 516, 573
		},
		/* 3 SS */
		{
			/* DCM 0 */
			 51, 103, 154, 206, 309, 412, 464, 516, 619, 688, 774, 860
		},
		/* 4 SS */
		{
			/* DCM 0 */
			 68, 137, 206, 275, 412, 550, 619, 688, 825, 917, 1032, 1147
		}
	},
	{ /*80 Mhz*/
		/* 1 SS */
		{
			/* DCM 0*/
			36, 72, 108, 144, 216, 288, 324, 360, 432, 480, 540, 600
		},
		/* 2 SS */
		{
			/* DCM 0 */
			 72, 144, 216, 288, 432, 576, 648, 720, 864, 960, 1080, 1201
		},
		/* 3 SS */
		{
			/* DCM 0 */
			 108, 216, 324, 432, 648, 864, 972, 1080, 1297, 1441, 1621, 1801
		},
		/* 4 SS */
		{
			/* DCM 0 */
			 144, 288, 432, 576, 864, 1152, 1297, 1141, 1729, 1921, 2161, 2401
		}
	},
	{ /*160 Mhz*/
		/* 1 SS */
		{
			/* DCM 0*/
			 72, 144, 216, 288, 432, 576, 648, 720, 864, 960, 1080, 1201
		},
		/* 2 SS */
		{
			/* DCM 0 */
			 144, 288, 432, 576, 864, 1152, 1297, 1441, 1729, 1921, 2161, 2401
		},
		/* 3 SS */
		{
			/* DCM 0 */
			 216, 432, 648, 864, 1297, 1729, 1945, 2161, 2594, 2882, 3242, 3602
		},
		/* 4 SS */
		{
			/* DCM 0 */
			 288, 576, 864, 1152, 1729, 2305, 2594, 2882, 3458, 3843, 4323, 4803
		},
	}
};

unsigned int mtk_mcs_to_rate(unsigned char mcs, unsigned char phy_mode, unsigned char bw, unsigned char sgi, unsigned char vht_nss, int unit)
{
#if defined(RTCONFIG_WLMODULE_MT7915D_AP) || defined(RTCONFIG_MT798X) || defined(RTCONFIG_MT799X)
#define MCSMAPTAB_5G MCSMappingRateTable
#else
#define MCSMAPTAB_5G MCSMappingRateTable_5G
#endif
#define MCSMAPTAB MCSMappingRateTable

	unsigned char Antenna = 0;
	int rate_count;
	int rate_index = 0;
	int value = 0;

	if(unit)
		rate_count = sizeof(MCSMAPTAB_5G)/sizeof(int);
	else
		rate_count = sizeof(MCSMAPTAB)/sizeof(int);
#if defined(RTCONFIG_WLMODULE_MT7915D_AP) || defined(RTCONFIG_MT798X) || defined(RTCONFIG_MT799X)
	if (phy_mode >= MODE_HE){
		if (vht_nss == 0) {	
			vht_nss = 1;
		}
		if (mcs >= MAX_NUM_HE_MCS_ENTRIES)
			mcs = MAX_NUM_HE_MCS_ENTRIES - 1;
		if (vht_nss > MAX_NUM_HE_SPATIAL_STREAMS)
			vht_nss = MAX_NUM_HE_SPATIAL_STREAMS;
		if (bw >= MAX_NUM_HE_BANDWIDTHS)
			bw = MAX_NUM_HE_BANDWIDTHS - 1;
		vht_nss--;
		value = he_mcs_phyrate_mapping_table[bw][vht_nss][mcs];
		return value;
	}else 
#endif
	if (phy_mode >= MODE_VHT){
		if (bw == BW_20)
			rate_index = 112 + ((vht_nss - 1) * 10) + (sgi * 160) + mcs;
		else if (bw == BW_40)
			rate_index = 152 + ((vht_nss - 1) * 10) + (sgi * 160) + mcs;
		else if (bw == BW_80)
			rate_index = 192 + ((vht_nss - 1) * 10) + (sgi * 160) + mcs;
		else if (bw == BW_160)
			rate_index = 232 + ((vht_nss - 1) * 10) + (sgi * 160) + mcs;
	}else if (phy_mode >= MODE_HTMIX){
		if ((phy_mode == MODE_HTMIX) || (phy_mode == MODE_HTGREENFIELD))
			Antenna = (mcs >> 3) + 1;
			/* map back to 1SS MCS , multiply by antenna numbers later */
		if (mcs > 7)
			mcs %= 8;
		rate_index = 16 + (bw * 24) + (sgi * 48) + mcs;
	}else if (phy_mode == MODE_OFDM)
		rate_index = mcs + 4;
	else if (phy_mode == MODE_CCK)
		rate_index = mcs;
	if (rate_index < 0)
		rate_index = 0;
	if (rate_index >= rate_count)
		rate_index = rate_count-1;
	if(unit){
		if (phy_mode < MODE_VHT)
			value = (MCSMAPTAB_5G[rate_index] * 5) / 10;
		else
			value =  MCSMAPTAB_5G[rate_index];
	}else{
		if (phy_mode < MODE_VHT)
			value = (MCSMAPTAB[rate_index] * 5) / 10;
		else
			value =  MCSMAPTAB[rate_index];
	}
	if (phy_mode >= MODE_HTMIX && phy_mode < MODE_VHT)
		value *= Antenna;
	return value;
}

#if defined(RTCONFIG_WLMODULE_MT7615E_AP) || defined(RTCONFIG_WLMODULE_MT7915D_AP)
void mtk_parse_ratedata(unsigned short ratedata, unsigned char *phymode, unsigned char *mcs, unsigned char *bw,
	unsigned char *vht_nss,	 unsigned char *sgi, unsigned char *stbc)
#else
void mtk_parse_ratedata(uint32_t ratedata, unsigned char *phymode, unsigned char *mcs, unsigned char *bw,
	unsigned char *vht_nss,	 unsigned char *sgi, unsigned char *stbc)
#endif
{
	HTTRANSMIT_SETTING ht;
	ht.word = ratedata;

	*phymode = ht.field.MODE;
	*mcs = ht.field.MCS;
	*bw = ht.field.BW;
	*sgi = ht.field.ShortGI;
	*stbc = ht.field.STBC;
	*vht_nss = 0;
	if (*phymode == MODE_VHT
#if defined(RTCONFIG_WLMODULE_MT7915D_AP) || defined(RTCONFIG_MT798X) || defined(RTCONFIG_MT799X)
		 || *phymode >= MODE_HE
#endif
	) {
		*vht_nss = ((*mcs >> 4) & 0x3) + 1;//get 0-3 nss from kernel, meaning 1-4 nss
	}
}

#ifdef RTCONFIG_AMAS
double get_wifi_maxpower(int band_type)
{
	return 0;
} 
double get_wifi_5G_maxpower()
{
	return 0;
}
double get_wifi_5GH_maxpower()
{
	return 0;
}
double get_wifi_6G_maxpower()
{
	return 0;
}
#endif

#if defined(RTCONFIG_MULTILAN_CFG)
/* get all wireless interfaces except onboarding/prelink interface */
char* get_wlan_ifnames(void)
{
	int band;
	char word[16], *next;
	char nv[16], result[256];
#if defined(RTCONFIG_VIF_ONBOARDING)
	char *obvif = NULL;

	snprintf(nv, sizeof(nv), "wl0.%d_ifname",
		(!nvram_get_int("re_mode")) ? nvram_get_int("obvif_cap_subunit") : nvram_get_int("obvif_re_subunit"));
	obvif = nvram_safe_get(nv);
#endif
#if defined(RTCONFIG_PRELINK)
	char *plkif = NULL;

	snprintf(nv, sizeof(nv), "wl%d.%d_ifname",
		(num_of_wl_if() - 1),
		(!nvram_get_int("re_mode")) ? nvram_get_int("plk_cap_subunit") : nvram_get_int("plk_re_subunit"));
	plkif = nvram_safe_get(nv);
#endif

	memset(result, 0, sizeof(result));
	snprintf(result, sizeof(result), "%s ", nvram_safe_get("wl_ifnames"));

	for (band = 0; band < MAX_NR_WL_IF; ++band) {
		SKIP_ABSENT_BAND(band);
		snprintf(nv, sizeof(nv), "wl%d_vifs", band);
		foreach (word, nvram_safe_get(nv), next) {
#if defined(RTCONFIG_VIF_ONBOARDING)
			if (obvif && !strcmp(word, obvif))
				continue;
#endif
#if defined(RTCONFIG_PRELINK)
			if (plkif && !strcmp(word, plkif))
				continue;
#endif
			strlcat(result, word, sizeof(result));
			strlcat(result, " ", sizeof(result));
		}
	}

	return strdup(result);
}
#endif

// nmp
static void akm_suite_selector(char *tmp, char *wl_auth, int auth_len)
{
	if(!strcmp(tmp, "1")) {
		strlcpy(wl_auth, "802.1x", auth_len);
	} else if(!strcmp(tmp, "2")) {
		strlcpy(wl_auth, "WPA-PSK", auth_len);
	} else if(!strcmp(tmp, "3")) {
		strlcpy(wl_auth, "FT-802.1x", auth_len);
	} else if(!strcmp(tmp, "4")) {
		strlcpy(wl_auth, "WPA-PSK-FT", auth_len);
	} else if(!strcmp(tmp, "5")) {
		strlcpy(wl_auth, "802.1x-SHA256", auth_len);
	} else if(!strcmp(tmp, "6")) {
		strlcpy(wl_auth, "WPA-PSK-SHA256", auth_len);
	} else if(!strcmp(tmp, "7")) {
		strlcpy(wl_auth, "TDLS", auth_len);
	} else if(!strcmp(tmp, "8")) {
		strlcpy(wl_auth, "WPA3-SAE", auth_len);
	} else if(!strcmp(tmp, "9")) {
		strlcpy(wl_auth, "FT-SAE", auth_len);
	} else if(!strcmp(tmp, "10")) {
		strlcpy(wl_auth, "AP-PEER-KEY", auth_len);
	} else if(!strcmp(tmp, "11")) {
		strlcpy(wl_auth, "802.1x-suite-B", auth_len);
	} else if(!strcmp(tmp, "12")) {
		strlcpy(wl_auth, "802.1x-suite-B-192", auth_len);
	} else if(!strcmp(tmp, "13")) {
		strlcpy(wl_auth, "FT-802.1x-SHA384", auth_len);
	} else if(!strcmp(tmp, "14")) {
		strlcpy(wl_auth, "FILS-SHA256", auth_len);
	} else if(!strcmp(tmp, "15")) {
		strlcpy(wl_auth, "FILS-SHA384", auth_len);
	} else if(!strcmp(tmp, "16")) {
		strlcpy(wl_auth, "FT-FILS-SHA256", auth_len);
	} else if(!strcmp(tmp, "17")) {
		strlcpy(wl_auth, "FT-FILS-SHA384", auth_len);
	} else if(!strcmp(tmp, "18")) {
		strlcpy(wl_auth, "OWE", auth_len);
	} else if(!strcmp(tmp, "19")) {
		strlcpy(wl_auth, "FT-WPA2-PSK-SHA384", auth_len);
	} else if(!strcmp(tmp, "20")) {
		strlcpy(wl_auth, "WPA2-PSK-SHA384", auth_len);
	} else if(!strcmp(tmp, "21")) {
		strlcpy(wl_auth, "PASN", auth_len);
	} else if(!strcmp(tmp, "22")) {
		strlcpy(wl_auth, "FT-802-1X-SHA384", auth_len);
	} else if(!strcmp(tmp, "23")) {
		strlcpy(wl_auth, "802_1X_SHA384", auth_len);
	} else if(!strcmp(tmp, "24")) {
		strlcpy(wl_auth, "SAE-EXT-KEY", auth_len);
	} else if(!strcmp(tmp, "25")) {
		strlcpy(wl_auth, "FT-SAE-EXT-KEY", auth_len);
	} else {
		strlcpy(wl_auth, "undefined", auth_len);
	}
}

#ifdef RTCONFIG_MULTILAN_CFG
void check_wireless_auth_from_sdn(char *mac, char *ifname, char *wl_auth, int auth_len)
{
	FILE *fp;
	char cmd[128] = {0}, tmp[8] = {0};

	snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s sta %s | grep AKMSuiteSelector 2>/dev/null", ifname, mac);
	if ((fp = popen(cmd, "r")) != NULL) {
		if (fscanf(fp, "AKMSuiteSelector=00-0f-ac-%s", tmp) == 1) {
			akm_suite_selector(tmp, wl_auth, auth_len);
		}
		pclose(fp);
	}
}
#else
void check_wireless_auth(char *mac, char *wl_auth, int auth_len)
{
	FILE *fp;
	char word[256], *next;
	char cmd[128] = {0}, tmp[8] = {0};
	int ret = 0;

	foreach (word, nvram_safe_get("wl_ifnames"), next)
	{
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s sta %s | grep AKMSuiteSelector 2>/dev/null", word, mac);
		if ((fp = popen(cmd, "r")) != NULL) {
			if (fscanf(fp, "AKMSuiteSelector=00-0f-ac-%s", tmp) == 1) {
				akm_suite_selector(tmp, wl_auth, auth_len);
			}
			pclose(fp);
			if(ret)
				break;
		}
	}
}
#endif

