/* ro_link.h -- Race On!: the link hooks (src/ro_game.c stubs: one cabinet) as the GMEN board's chip model (src/ro_gmen.c) sees it */
#ifndef RO_LINK_H
#define RO_LINK_H
#include <stdint.h>

enum { RO_PKT_ASYNC = 0, RO_PKT_ISO = 1 };      /* what a bus packet is: an asynchronous one (to a node, or all) or an isochronous one */
#define RO_PKT_MAXQ 300                         /* the largest packet carried, in quadlets (header + data + the status word) */

int  ro_link_nodes(void);                       /* the cabinets on the bus while linked; 0 = not linked (one cabinet: the chip pretends) */
int  ro_link_node(void);                        /* this cabinet's node (PHY) number, 0..nodes-1 */
/* a packet onto the bus, as the receiving chip will see it (receive format, status word last), stamped with the sender's game time t */
void ro_link_send(int kind, int dst_node, const uint32_t *q, int n, uint64_t t);
/* the bus's packets due by game time t into this chip (ro_fw_deliver) */
void ro_link_deliver(uint64_t t);
void ro_fw_deliver(int kind, int src_node, const uint32_t *q, int n);   /* src/ro_gmen.c */

#endif
