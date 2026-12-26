// SPDX-FileCopyrightText: 2026 James Harton
//
// SPDX-License-Identifier: Apache-2.0
//
#include <err.h>
#include <stdlib.h>
#include <string.h>
#include <net/if.h>
#include <netlink/genl/genl.h>
#include <netlink/genl/ctrl.h>
#include <linux/nl80211.h>

#define USAGE "Usage: power_save <ifname> <on | off>"

int main(int argc, char **argv)
{
    if (argc != 3)
        errx(EXIT_FAILURE, USAGE);

    uint32_t ps_state;
    if (strcmp(argv[2], "on") == 0)
        ps_state = NL80211_PS_ENABLED;
    else if (strcmp(argv[2], "off") == 0)
        ps_state = NL80211_PS_DISABLED;
    else
        errx(EXIT_FAILURE, USAGE);

    uint32_t ifindex = if_nametoindex(argv[1]);
    if (ifindex == 0)
        errx(EXIT_FAILURE, "Specify a WiFi device that works: %s", argv[1]);

    struct nl_sock *nl_sock = nl_socket_alloc();
    if (!nl_sock)
        err(EXIT_FAILURE, "nl_socket_alloc");

    if (genl_connect(nl_sock))
        err(EXIT_FAILURE, "genl_connect");

    int nl80211_id = genl_ctrl_resolve(nl_sock, "nl80211");
    if (nl80211_id < 0)
        err(EXIT_FAILURE, "genl_ctrl_resolve(nl80211)");

    struct nl_msg *msg = nlmsg_alloc();
    if (!msg)
        err(EXIT_FAILURE, "nlmsg_alloc");

    genlmsg_put(msg, 0, 0, nl80211_id, 0, 0, NL80211_CMD_SET_POWER_SAVE, 0);
    nla_put_u32(msg, NL80211_ATTR_IFINDEX, ifindex);
    nla_put_u32(msg, NL80211_ATTR_PS_STATE, ps_state);

    int rc = nl_send_sync(nl_sock, msg);
    if (rc < 0)
        errx(EXIT_FAILURE, "Setting power save on %s failed: %s", argv[1], nl_geterror(rc));

    nl_socket_free(nl_sock);
    return 0;
}
