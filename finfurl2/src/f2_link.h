/* f2_link.h -- Final Furlong 2's cabinet link (src/f2_link.c; Gunmen Wars' design: gunwars/LINK.md) as the GMEN board's chip model (src/f2_gmen.c) sees it */
#ifndef F2_LINK_H
#define F2_LINK_H
#include <stdint.h>

enum { F2_PKT_ASYNC = 0, F2_PKT_ISO = 1 };      /* what a bus packet is: an asynchronous one (to a node, or all) or an isochronous one */
#define F2_PKT_MAXQ 300                         /* the largest packet carried, in quadlets (header + data + the status word) */

int  f2_link_nodes(void);                       /* the cabinets on the bus while linked; 0 = not linked (one cabinet: the chip pretends) */
int  f2_link_node(void);                        /* this cabinet's node (PHY) number, 0..nodes-1 */
/* a packet onto the bus, as the receiving chip will see it (receive format, status word last), stamped with the sender's game time t */
void f2_link_send(int kind, int dst_node, const uint32_t *q, int n, uint64_t t);
/* the bus's packets due by game time t into this chip (f2_fw_deliver) */
void f2_link_deliver(uint64_t t);
void f2_fw_deliver(int kind, int src_node, const uint32_t *q, int n);   /* src/f2_gmen.c */

#endif
