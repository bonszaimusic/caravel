/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-1 test backend: 5 slots x 2 atomic copies x 2 sectors, E8000..FBFFF.
 * This deliberately uses the STOCK updater's VM-backup margin. Custom OTA staging,
 * user samples, native projects, FM6 bank and settings retain their existing ranges.
 * Sector tails F00..FFF stay erased so boot/update record scans cannot see payload.
 */
#include "home_store_types.h"
#include "home_store_codec.h"
#define HP_HW_BASE 0xE8000u
#define HP_HW_COPY 8192u
#if CARAVEL_FORMAT2
#define HP_HW_MAGIC 0x32504649u   /* FORMAT 2: the store of the performance projects, new generation ("IFP2") */
#define HP_HW_MAGIC_OLD 0x32504648u
#else
#define HP_HW_MAGIC 0x32504648u
#endif
_Static_assert(HP_HW_DATA<=7168u,"Performance project exceeds two protected sectors");
_Static_assert(UP_SLOTS<64u,"User preset origin must fit codec high bits");
_Static_assert(NPAGES-NPAGES_FX_SESSION_ONLY<63u+(CARAVEL_UX_EVOLVE?4u:0u),"Revisit packed page field before adding more persisted pages");   /* a source-page hint past 62 reads as unknown */
_Static_assert(NTRK==4&&HP_ROWS==32&&HP_EVENTS==128,"Revisit hardware codec dimensions");
_Static_assert(sizeof(proj_wire_u.raw)>=sizeof(hp_store_t),"HPM1 scratch exceeds native transfer workspace");
#define hp_io (*(hp_store_t *)(void *)proj_wire_u.raw)
#if HP_SNAPSHOT_STORE
#define HP_PENDING_BYTES (HP_V2_META+2u)
#else
#define HP_PENDING_BYTES HP_HW_META
#endif
static uint8_t hp_pending[4][HP_PENDING_BYTES] __attribute__((section(".pool")));
static uint8_t hp_pending_mask;
static uint32_t hp_as_seen,hp_as_saved,hp_as_time,hp_as_poll,hp_retry;
#define HP_LP_KEPT (HP_SNAPSHOT_STORE && CARAVEL_UX_CAPTURE)
/* ELASTIC's springs go in the loops' trailer (home_store_springs.h) */
#define HP_SP_KEPT (HP_LP_KEPT && CARAVEL_ELASTIC_P1 && CARAVEL_ELASTIC_PLAYABLE && CARAVEL_UX_EVOLVE && CARAVEL_UX_LAYERS)
#if HP_SP_KEPT
static uint32_t hp_sp_sig(void);
#endif
#include "home_store_common.c"
#if HP_SP_KEPT
#include "home_store_springs.h"
#define HP_SP_MAX (NTRK*HP_SP_REC)
#else
#define HP_SP_MAX 0u
#endif
/* CAPTURE loops kept with a project: a trailer behind the project's data in the same copy (logical offset header.size),
 * written before the header, so project and loops are one commit. Firmware without it reads header.size bytes only and
 * drops the trailer when it saves that project again. hp_lp is the trailer of the save in progress (hp_lp_slot, 255: none);
 * a commit of any other slot carries the slot's trailer over from its current copy. */
#if HP_LP_KEPT
#define HP_LP_MAGIC 0x504F4F4Cu                  /* "LOOP" */
#define HP_LP_ROOM 7168u                         /* the payload of one copy */
typedef struct {uint32_t magic;uint16_t size,ver;uint32_t crc;} hp_lp_head_t;
#define HP_LP_MAX (sizeof(hp_lp_head_t)+NTRK*CAP_REC_MAX+HP_SP_MAX)
static uint8_t hp_lp[HP_LP_MAX] __attribute__((aligned(4)));
static uint16_t hp_lp_n;
static uint8_t hp_lp_slot=255u,hp_lp_skipped,hp_lp_loops;
/* takes the loops and springs as they are now for a save of slot, whose project data is payload bytes long */
static void hp_lp_take(uint32_t slot,uint32_t payload){
 uint32_t room=payload<HP_LP_ROOM?HP_LP_ROOM-payload:0u,n=0,skipped=0;
 if(room>HP_LP_MAX)room=HP_LP_MAX;
 uint32_t sp=0;
#if HP_SP_KEPT
 uint8_t spr[HP_SP_MAX];                          /* small, and not to be lost to a long loop: their room comes first */
 for(uint32_t t=0;t<NTRK;t++)sp+=hp_sp_pack(t,spr+sp);
 if(sizeof(hp_lp_head_t)+sp>room)sp=0;
#endif
 if(room>sizeof(hp_lp_head_t)+sp){fm1_irq_off();n=cap_export(hp_lp+sizeof(hp_lp_head_t),room-sizeof(hp_lp_head_t)-sp,&skipped);fm1_irq_on();}
 hp_lp_loops=n!=0u;
#if HP_SP_KEPT
 memcpy(hp_lp+sizeof(hp_lp_head_t)+n,spr,sp);n+=sp;
#endif
 if(n){hp_lp_head_t h={HP_LP_MAGIC,(uint16_t)n,1u,hp_hash(hp_lp+sizeof h,n)};memcpy(hp_lp,&h,sizeof h);n+=sizeof h;}
 hp_lp_n=(uint16_t)n;hp_lp_slot=(uint8_t)slot;hp_lp_skipped=(uint8_t)skipped;
}
#endif

typedef struct {uint32_t magic,version,size,seq,crc,flags,rsv,hcrc;} hp_hw_header_t;
static uint32_t hp_hw_addr(uint32_t slot,uint32_t copy){return HP_HW_BASE+slot*4*ST_SECTOR+copy*HP_HW_COPY;}
static uint32_t hp_hw_piece(uint32_t logical){return 256u+(logical/3584u)*4096u+logical%3584u;}
static int hp_hw_read(uint32_t base,uint32_t off,void*dst,uint32_t n){uint8_t*d=dst;while(n){uint32_t k=3584u-off%3584u;if(k>n)k=n;if(st_read(base+hp_hw_piece(off),d,k))return -1;off+=k;d+=k;n-=k;}return 0;}
static int hp_hw_size_ok(const hp_hw_header_t*h){
#if CARAVEL_FORMAT2
 if(h->version!=6u)return 0;
 if(h->flags)return h->size==0;
 return h->size>sizeof(project_store_t)&&h->size<=sizeof(project_store_t)+HP_V2_META&&h->rsv==HP_RAW_META;
#else
 if(h->flags)return h->size==0&&(h->version==1||h->version==2||h->version==3
#if HP_EL_PROJECT
 ||h->version==4||h->version==5
#endif
 );
 if(h->version==1)return h->size==HP_HW_DATA;
#if HP_SNAPSHOT_STORE
 if(h->version==2||h->version==3
#if HP_EL_PROJECT
 ||h->version==4||h->version==5
#endif
 )return h->size>sizeof(project_store_t)&&
 h->size<=sizeof(project_store_t)+HP_V2_META&&
 h->rsv==(h->version==2?HP_RAW_META_V2:
          h->version==3?HP_RAW_META_V3:HP_RAW_META); /* v4 ELASTIC extension */

#endif
 return 0;
#endif
}
static int hp_hw_head(uint32_t slot,uint32_t copy,hp_hw_header_t*h){
 if(slot>4||st_read(hp_hw_addr(slot,copy),h,sizeof*h)||h->magic!=HP_HW_MAGIC||!hp_hw_size_ok(h)||h->flags>1||h->hcrc!=hp_hash(h,28))return 0;
 uint8_t b[256];uint32_t hash=2166136261u;
 for(uint32_t off=0;off<h->size;){uint32_t k=h->size-off;if(k>sizeof b)k=sizeof b;if(hp_hw_read(hp_hw_addr(slot,copy),off,b,k))return 0;for(uint32_t j=0;j<k;j++){hash^=b[j];hash*=16777619u;}off+=k;}
 return hash==h->crc;
}
#if CARAVEL_FORMAT2
/* the newest record of the old generation in a slot (HP_HW_MAGIC_OLD): its header is valid and it holds a project, and no
 * record of today's generation is newer. The payload is not read (it is never loaded): a header is enough to say "old". */
static uint32_t hp_hw_old_seq(uint32_t slot,int*has){
 hp_hw_header_t x;uint32_t s=0;int v=0;*has=0;
 for(uint32_t c=0;c<2;c++){
  if(slot>4||st_read(hp_hw_addr(slot,c),&x,sizeof x)||x.magic!=HP_HW_MAGIC_OLD||x.hcrc!=hp_hash(&x,28))continue;
  if(!v||(int32_t)(x.seq-s)>0){s=x.seq;v=1;*has=!x.flags&&x.size>0;}
 }
 return v?s:0;
}
#endif
static int hp_hw_current(uint32_t slot,hp_hw_header_t*h){hp_hw_header_t a,b;int va=hp_hw_head(slot,0,&a),vb=hp_hw_head(slot,1,&b);if(!va&&!vb)return -1;if(vb&&(!va||(int32_t)(b.seq-a.seq)>0)){*h=b;return 1;}*h=a;return 0;}
#if CARAVEL_FORMAT2 && !CARAVEL_FX_ARCH_V2
/* The current committed record's outer checksum is verified by hp_hw_current.
 * Inspect the native wire before any feature-dependent HOME/FX decoding. The
 * hold belongs to the disk record, not the editable project's trial state. */
static uint8_t hp_as_a7_protected;
static int hp_hw_a7_autosave(void){
 hp_hw_header_t h;int copy=hp_hw_current(4,&h);
 if(copy<0||h.flags)return 0;
 proj_wire_gen++;
 if(hp_hw_read(hp_hw_addr(4,copy),0,&hp_io.native,sizeof hp_io.native))
  return 1; /* a previously verified record became unreadable; do not write */
 return proj_wire_a7(&hp_io.native);
}
#endif
static void hp_hw_seal(void){hp_io.magic=HP_MAGIC;hp_io.crc=hp_hash((uint8_t*)&hp_io+32,hp_io.size-32);hp_io.reserved[0]=hp_hash(&hp_io,20);}
static int hp_pending_pack(uint8_t*out,const hp_store_t*p){
#if HP_SNAPSHOT_STORE
 uint8_t temp[HP_V2_META];
 uint32_t n=p->version>=2?p->reserved[1]:hp_v2_encode(temp,&p->model,&p->pair,0);
 if(!n||n>HP_V2_META)return 0;
 /* Pending bytes 15..14: 10=v2, 00=v3, 01=v4, 11=v5; payload <4096.
  * Existing v2/v3 pending blobs remain decodable; no extra RAM staging. */
 uint32_t version_tag=p->version==2?0x8000u:p->version==4?0x4000u:p->version==5?0xC000u:0u;
 memcpy(out+2,p->version>=2?(const uint8_t*)&p->model:temp,n);
 hp_put(out,n|version_tag,2);
#else
 hp_meta_pack(out,&p->model,&p->pair);
#endif
 return 1;
}
static void hp_pending_unpack(const uint8_t*in){
#if HP_SNAPSHOT_STORE
 uint32_t w=hp_take(in,2),n=w&0x3FFFu,tag=w&0xC000u;
 hp_io.version=CARAVEL_FORMAT2?6:tag==0x8000u?2:tag==0x4000u?4:tag==0xC000u?5:tag==0u?3:255;
 hp_io.size=HP_V2_SIZE;hp_io.reserved[1]=n;
 hp_io.reserved[2]=hp_io.version==2?HP_RAW_META_V2:
                   hp_io.version==3?HP_RAW_META_V3:HP_RAW_META;
 if(n<=HP_V2_META)memcpy(&hp_io.model,in+2,n);
#else
 hp_io.version=1;hp_io.size=sizeof hp_io;hp_meta_unpack(&hp_io.model,&hp_io.pair,in);
#endif
 hp_hw_seal();
}
static const hp_store_t*hp_slot_disk(uint32_t slot){
 hp_hw_header_t h;int copy=hp_hw_current(slot,&h);if(copy<0||h.flags)return 0;
 for(uint32_t pass=0;pass<2;pass++){
  if(pass){copy^=1;if(!hp_hw_head(slot,copy,&h)||h.flags)return 0;}
  proj_wire_gen++;memset(&hp_io,0,sizeof hp_io);
  uint32_t n=h.size-sizeof hp_io.native;
  if(hp_hw_read(hp_hw_addr(slot,copy),0,&hp_io.native,sizeof hp_io.native)||hp_hw_read(hp_hw_addr(slot,copy),sizeof hp_io.native,&hp_io.model,n))continue;
  hp_io.version=1;hp_io.size=sizeof hp_io;
#if HP_SNAPSHOT_STORE
  if(h.version==2||h.version==3||(CARAVEL_FORMAT2&&h.version==6)
#if HP_EL_PROJECT
  ||h.version==4||h.version==5
#endif
  ){hp_io.version=h.version;hp_io.size=HP_V2_SIZE;hp_io.reserved[1]=n;hp_io.reserved[2]=h.rsv;}
  else
#endif
  hp_meta_unpack(&hp_io.model,&hp_io.pair,(const uint8_t*)&hp_io.model);
  hp_io.seq=h.seq;hp_hw_seal();if(hp_capsule_ok(&hp_io))return &hp_io;
 }return 0;
}
static const hp_store_t*hp_slot(uint32_t slot){if(slot<4&&(hp_pending_mask&(1u<<slot))){proj_wire_gen++;memset(&hp_io,0,sizeof hp_io);hp_io.native=proj_slot[slot];hp_pending_unpack(hp_pending[slot]);return hp_capsule_ok(&hp_io)?&hp_io:0;}return hp_slot_disk(slot);}
static int hp_hw_prog(uint32_t base,uint32_t off,const uint8_t*src,uint32_t n){while(n){uint32_t physical=base+hp_hw_piece(off),k=256u-(physical&255u);if(k>n)k=n;if(st_prog(physical,src,k))return -1;off+=k;src+=k;n-=k;}return 0;}
#if HP_LP_KEPT
/* the trailer behind size bytes of the copy at base: its length with the head, 0 when there is none that checks */
static uint32_t hp_lp_check(uint32_t base,uint32_t size){
 hp_lp_head_t h;uint8_t b[128];uint32_t hash=2166136261u;
 if(size+sizeof h>HP_LP_ROOM||hp_hw_read(base,size,&h,sizeof h)||h.magic!=HP_LP_MAGIC||h.ver!=1u||!h.size||h.size>HP_LP_MAX-sizeof h||size+sizeof h+h.size>HP_LP_ROOM)return 0;
 for(uint32_t off=0;off<h.size;){uint32_t k=h.size-off;if(k>sizeof b)k=sizeof b;if(hp_hw_read(base,size+sizeof h+off,b,k))return 0;for(uint32_t j=0;j<k;j++){hash^=b[j];hash*=16777619u;}off+=k;}
 return hash==h.crc?sizeof h+h.size:0u;
}
/* writes behind the new copy's data (base, size): the trailer taken for this slot, else the one its current copy carries */
static int hp_lp_commit(uint32_t slot,uint32_t base,uint32_t size,uint32_t from,uint32_t from_size){
 if(slot==hp_lp_slot)return !hp_lp_n||size+hp_lp_n>HP_LP_ROOM||!hp_hw_prog(base,size,hp_lp,hp_lp_n);
 uint32_t n=from?hp_lp_check(from,from_size):0u;
 if(!n||size+n>HP_LP_ROOM)return 1;
 for(uint32_t off=0;off<n;){uint8_t b[128];uint32_t k=n-off;if(k>sizeof b)k=sizeof b;if(hp_hw_read(from,from_size+off,b,k)||hp_hw_prog(base,size+off,b,k))return 0;off+=k;}
 return 1;
}
#endif
static int hp_hw_commit(uint32_t slot,const uint8_t*meta,const project_store_t*native,int erase){
 hp_hw_header_t old,h={0};int cur=hp_hw_current(slot,&old);uint32_t to=cur==0?1:0,base=hp_hw_addr(slot,to);
 h.magic=HP_HW_MAGIC;h.version=CARAVEL_FORMAT2?6:1;h.size=erase?0:HP_HW_DATA;h.seq=cur<0?1:old.seq+1;h.flags=!!erase;
#if CARAVEL_FORMAT2
 {int has;uint32_t os=hp_hw_old_seq(slot,&has);if(has&&(cur<0||(int32_t)(os-old.seq)>=0))h.seq=os+1;}   /* (newer than the old generation's last, which stays in its sector) */
#endif
h.crc=2166136261u;
#if !HP_SNAPSHOT_STORE
 for(uint32_t off=0;off<h.size;off++){uint8_t v=off<sizeof*native?((const uint8_t*)native)[off]:meta[off-sizeof*native];h.crc=(h.crc^v)*16777619u;}
#endif
#if HP_SNAPSHOT_STORE
 if(!erase){uint32_t w=hp_take(meta,2),n=w&0x3FFFu,tag=w&0xC000u;
  if(!n||n>HP_V2_META)return 0;
  meta+=2;h.version=CARAVEL_FORMAT2?6:tag==0x8000u?2:tag==0x4000u?4:tag==0xC000u?5:3;
  h.size=sizeof*native+n;
  h.rsv=h.version==2?HP_RAW_META_V2:
        h.version==3?HP_RAW_META_V3:HP_RAW_META;
  h.crc=2166136261u;for(uint32_t off=0;off<h.size;off++){uint8_t v=off<sizeof*native?((const uint8_t*)native)[off]:meta[off-sizeof*native];h.crc=(h.crc^v)*16777619u;}
 }
#endif
 h.hcrc=hp_hash(&h,28);
 if(st_erase(base)||st_erase(base+4096))return 0;
 for(uint32_t off=0;off<h.size;){uint8_t b[256];uint32_t physical=base+hp_hw_piece(off),k=256u-(physical&255u);if(k>h.size-off)k=h.size-off;for(uint32_t j=0;j<k;j++){uint32_t p=off+j;b[j]=p<sizeof*native?((const uint8_t*)native)[p]:meta[p-sizeof*native];}if(st_prog(physical,b,k))return 0;off+=k;}
#if HP_LP_KEPT
 if(!erase&&!hp_lp_commit(slot,base,h.size,cur<0||old.flags?0u:hp_hw_addr(slot,(uint32_t)cur),cur<0?0u:old.size))return 0;
#endif
 if(st_prog(base,&h,sizeof h))return 0;hp_hw_header_t check;if(!hp_hw_head(slot,to,&check)||memcmp(&h,&check,sizeof h))return 0;
#if HP_LP_KEPT
 if(slot==hp_lp_slot)hp_lp_slot=255u;
#endif
 return 1;
}
#if HP_LP_KEPT
/* ---- the loops for the USB backup (editor_backup.c): the trailer as it is stored, head and records ---- */
/* a slot's trailer in flash: its length (0: none), where its copy starts and where in it the trailer is */
static uint32_t hp_lp_find(uint32_t slot,uint32_t*base,uint32_t*at){
 hp_hw_header_t h;int copy=hp_hw_current(slot,&h);if(copy<0||h.flags)return 0;
 *base=hp_hw_addr(slot,(uint32_t)copy);*at=h.size;return hp_lp_check(*base,h.size);
}
static int hp_lp_ok(const uint8_t*b,uint32_t n){
 hp_lp_head_t h;uint32_t at=sizeof h,seen=0;
 if(n<sizeof h||n>HP_LP_MAX)return 0;
 memcpy(&h,b,sizeof h);
 if(h.magic!=HP_LP_MAGIC||h.ver!=1u||h.size!=n-sizeof h||hp_hash(b+sizeof h,h.size)!=h.crc)return 0;
 while(at<n){
  uint32_t size=0;
#if HP_SP_KEPT
  if(hp_sp_ok(b+at,n-at))size=HP_SP_REC;
#endif
  if(!size)size=cap_record_size(b+at,n-at);
  if(!size||(seen&(1u<<b[at])))return 0;seen|=1u<<b[at];at+=size;
 }
 return seen!=0u;
}
static uint8_t hp_lq[HP_LP_MAX] __attribute__((section(".pool"),aligned(4)));  /* a slot's trailer, read to be taken over */
static uint16_t hp_lq_n;
/* a trailer's loops into CAPTURE; one without loops leaves the playing ones. Audio interrupt off (or inside it). */
static __attribute__((noinline)) void hp_lp_loops_in(const uint8_t*b,uint32_t n){
 uint32_t at=sizeof(hp_lp_head_t),size,begun=0;
 for(;at<n;at+=size){
#if HP_SP_KEPT
  if((b[at]&0xF0u)==HP_SP_TAG){size=HP_SP_REC;continue;}
#endif
  size=cap_record_size(b+at,n-at);if(!size)break;
  if(!begun){cap_import_begin();begun=1;}
  cap_import(b+at);
 }
}
/* ... and its springs */
static __attribute__((noinline)) void hp_lp_springs_in(const uint8_t*b,uint32_t n){
#if HP_SP_KEPT
 uint32_t at=sizeof(hp_lp_head_t),size;
 hp_sp_pend=0;
 for(;at<n;at+=size){
  if((b[at]&0xF0u)==HP_SP_TAG){if(!hp_sp_ok(b+at,n-at))break;hp_sp_take_record(b+at);size=HP_SP_REC;continue;}
  size=cap_record_size(b+at,n-at);if(!size)break;
 }
 hp_sp_poll();
#else
 (void)b;(void)n;
#endif
}
/* the slot's trailer into hp_lq: from the save still waiting in RAM, else from flash (also while playing) */
static __attribute__((noinline)) void hp_lp_read(uint32_t slot){
 uint32_t n,base,at;
 if(slot==hp_lp_slot&&slot<4u&&(hp_pending_mask&(1u<<slot))){n=hp_lp_n;memcpy(hp_lq,hp_lp,n);}
 else{n=hp_lp_find(slot,&base,&at);if(n&&hp_hw_read(base,at,hp_lq,n))n=0;}
 hp_lq_n=(uint16_t)n;
}
/* a stopped LOAD. A project without loops leaves the playing ones as they are; one with loops replaces all four. */
static void hp_lp_load(uint32_t slot){
 hp_lp_read(slot);
 fm1_irq_off();hp_lp_loops_in(hp_lq,hp_lq_n);fm1_irq_on();
 hp_lp_springs_in(hp_lq,hp_lq_n);
}
/* a checked trailer (USB backup) becomes the playing loops and the springs */
static void hp_lp_apply(const uint8_t*b,uint32_t n){
 fm1_irq_off();cap_import_begin();hp_lp_loops_in(b,n);fm1_irq_on();
#if CARAVEL_ELASTIC_P1
 hp_elastic_p1_clear();
#endif
 hp_lp_springs_in(b,n);
}
/* ---- a LOAD while playing (project_launch.c): the same as a stopped one takes ---- */
static void launch_stage(uint32_t slot){hp_lp_read(slot);}       /* main loop, no launch pending */
static void launch_loops(void){                   /* audio, where the queued steps take over */
 uint32_t i;
 cap_zero=perf_bars_q16;                           /* the new steps begin here */
 hp_lp_loops_in(hp_lq,hp_lq_n);
 for(i=0;i<NTRK;i++)if(cap_wait[i]&&cap_st[i]==2u)cap_resume(i);   /* (saved paused: it stays so) */
 cap_tick();                                      /* their first notes sound in this block, with the new steps */
}
static void launch_springs(void){                 /* main loop */
#if CARAVEL_ELASTIC_P1
 hp_elastic_p1_clear();
#endif
 hp_lp_springs_in(hp_lq,hp_lq_n);
}
/* writes the slot's project again with these loops (n 0: without). b may be the staging RAM that hp_slot_disk reuses.
 * 0 ok, 2 no project there or no room, 4 not written */
static uint32_t hp_lp_store(uint32_t slot,const uint8_t*b,uint32_t n){
 if(slot>=4u||transport_busy()||!flash_ok||hp_pending_mask||project_compat_save_blocked(slot))return 4;
 memcpy(hp_lp,b,n);hp_lp_n=(uint16_t)n;hp_lp_slot=(uint8_t)slot;
 const hp_store_t*p=hp_slot_disk(slot);
 if(!p||!hp_pending_pack(hp_pending[slot],p)||(n&&sizeof p->native+(hp_take(hp_pending[slot],2)&0x3FFFu)+n>HP_LP_ROOM)){hp_lp_slot=255u;return 2;}
 proj_slot[slot]=p->native;
 if(!hp_hw_commit(slot,hp_pending[slot],&proj_slot[slot],0)){hp_lp_slot=255u;return 4;}
 return 0;
}
#else
static void launch_stage(uint32_t slot){(void)slot;}
static void launch_loops(void){}
static void launch_springs(void){
#if CARAVEL_ELASTIC_P1
 hp_elastic_p1_clear();
#endif
}
#endif
static int hp_save_native(uint32_t slot,const project_store_t*p){
#if HP_SNAPSHOT_STORE
 (void)slot;(void)p;return 0; /* combined header-last copy is authoritative */
#else
 return st_save(slot==4?OBJ_AUTOSAVE:OBJ_PROJECT0+slot,p,sizeof*p);
#endif
}
static uint32_t hp_pref_value(void){uint32_t v=(ui_prefs3>>3)&3;return v==1?0:v==2?2:1;}
static const char*hp_save_why(void){
#if HP_SNAPSHOT_STORE
 return hp_encode_too_big?"TOO LARGE: NOT SAVED":"BAD DATA / NOT SAVED";
#else
 return "TOO LARGE: NOT SAVED";
#endif
}
static int hp_project_save(uint32_t slot,const char*name){
 if(project_compat_save_blocked(slot))return 1;
 if(slot>=4||0){ui_message("STOP SONG FIRST");return 1;}if(!flash_ok){ui_message("FLASH UNAVAILABLE");return 2;}
 proj_wire_gen++;if(!hp_capture(&hp_io)){ui_message(hp_save_why());return 2;}
 if(name){memset(proj_scratch.name,0,sizeof proj_scratch.name);str_cpy(proj_scratch.name,name,sizeof proj_scratch.name);proj_scratch.sum=proj_sum(&proj_scratch);if(!proj_pack(&hp_io.native,&proj_scratch))return 2;}
 if(!hp_pending_pack(hp_pending[slot],&hp_io)){ui_message("TOO LARGE: NOT SAVED");return 2;}
#if HP_LP_KEPT
 hp_lp_take(slot,sizeof hp_io.native+(hp_take(hp_pending[slot],2)&0x3FFFu));
#endif
 memcpy(&proj_slot[slot],&hp_io.native,sizeof hp_io.native);hp_pending_mask|=1u<<slot;project_ram_set(project_ram_mask()|(1u<<slot));proj_cur=slot;pat_from_set(slot+1);proj_name_get(proj_name,(uint8_t*)proj_scratch.name);
 if(transport_busy()){ui_message("SAVED / STOP TO COMMIT");project_compat_saved();return 0;}
 if(hp_save_native(slot,&proj_slot[slot])||!hp_hw_commit(slot,hp_pending[slot],&proj_slot[slot],0)){ui_message("RAM: SAVE ERROR / RETRY");hp_retry=fm1_ms;return 2;}
 hp_pending_mask&=~(1u<<slot);project_ram_set(project_ram_mask()&~(1u<<slot));
#if HP_LP_KEPT
 ui_message(hp_lp_skipped?"SAVED / LOOP TOO BIG":hp_lp_loops?"SAVED: SOUND + LOOPS":"SAVED: SOUND+HOME+PAIR");
#else
 ui_message("SAVED: SOUND+HOME+PAIR");
#endif
 project_compat_saved();return 0;
}
static int hp_project_load(uint32_t slot){const hp_store_t*p=hp_slot(slot);if(!p)return 0;
 if(!proj_import(&proj_scratch,&p->native,sizeof p->native))return 1;
 if(project_compat_request(&proj_scratch,slot))return 1;
#if CARAVEL_ELASTIC_P1
 hp_elastic_p1_clear();
#endif
 if(!hp_restore(p)){ui_message("PERF PROJECT INVALID");return 1;}proj_cur=slot;pat_from_set(slot+1);go_home();ui_message(project_compat_state.trial?"TEST LOADED / SAVE A COPY":
#if CARAVEL_FX_ARCH_V2
 hp_fx_has_ambiguous_size()?"STR/SIZE: REMAP TARGETS":
#endif
 "LOADED: SOUND + HOME + PAIR");
#if HP_LP_KEPT
 hp_lp_load(slot);
#endif
 return 1;}
/* USB restore writes a validated saved project, without replacing the working sound. */
static int hp_project_import(uint32_t slot,const hp_store_t*p){
 if(slot>=4||transport_busy()||!flash_ok||project_compat_save_blocked(slot))return 0;
 if(!hp_capsule_ok(p)||!proj_import(&proj_scratch,&p->native,sizeof p->native)||!proj_engines_ok(&proj_scratch))return 0;
#if HP_SNAPSHOT_STORE
 if(p->version==2||p->version==3||(CARAVEL_FORMAT2&&p->version==6)
#if HP_EL_PROJECT
 ||p->version==4||p->version==5
#endif
 ){
  uint8_t raw[HP_RAW_META] __attribute__((aligned(4)));if(!hp_v2_decode(p,raw))return 0;
  const hp_pair_store_t*q=(const void*)(raw+HP_HW_PAIR);
  if(q->on)for(uint32_t m=0;m<2;m++){proj_trk_t*t=&proj_scratch.t[m?q->b:q->a];if(!pair_engine_ok(t->engine)||(uint32_t)t->p[P_VOICE]>V_UNISON)return 0;}
 }
#endif
 if(p->version==1&&p->pair.on)for(uint32_t m=0;m<2;m++){proj_trk_t*t=&proj_scratch.t[m?p->pair.b:p->pair.a];if(!pair_engine_ok(t->engine)||(uint32_t)t->p[P_VOICE]>V_UNISON)return 0;}
 if(!hp_pending_pack(hp_pending[slot],p))return 0;proj_slot[slot]=p->native;
#if HP_LP_KEPT
 hp_lp_n=0;hp_lp_slot=(uint8_t)slot;
#endif
 hp_pending_mask|=1u<<slot;project_ram_set(project_ram_mask()|(1u<<slot));
 if(hp_save_native(slot,&proj_slot[slot])||!hp_hw_commit(slot,hp_pending[slot],&proj_slot[slot],0)){hp_retry=fm1_ms;return 0;}
 hp_pending_mask&=~(1u<<slot);project_ram_set(project_ram_mask()&~(1u<<slot));return 1;
}
/* Rename the stored snapshot, including any pending RAM snapshot. */
static int hp_project_rename(uint32_t slot,const char*name){
 if(transport_busy()){ui_message("STOP TO SAVE");return 1;}
 const hp_store_t*p=hp_slot(slot);
 if(!p)return -1;
 if(!proj_import(&proj_scratch,&p->native,sizeof p->native))return 2;
 memset(proj_scratch.name,0,sizeof proj_scratch.name);str_cpy(proj_scratch.name,name,sizeof proj_scratch.name);
 if(!proj_pack(&hp_io.native,&proj_scratch))return 2;
 if(!hp_pending_pack(hp_pending[slot],&hp_io))return 2;proj_slot[slot]=hp_io.native;
 hp_pending_mask|=1u<<slot;project_ram_set(project_ram_mask()|(1u<<slot));
 if(hp_save_native(slot,&proj_slot[slot])||!hp_hw_commit(slot,hp_pending[slot],&proj_slot[slot],0)){ui_message("RAM: SAVE ERROR / RETRY");hp_retry=fm1_ms;return 2;}
 hp_pending_mask&=~(1u<<slot);project_ram_set(project_ram_mask()&~(1u<<slot));
 if(proj_cur==slot)proj_name_get(proj_name,(const uint8_t*)proj_scratch.name);ui_message("RENAMED");return 0;
}
static void hp_autosave_poll(void){
#if HP_SP_KEPT
 hp_sp_poll();                                     /* springs of a load whose engine was still changing */
#endif
 if(!flash_ok)return;
 if(hp_pref_value()!=hp_default){uint32_t v=hp_default==0?1:hp_default==2?2:0;ui_prefs3=(ui_prefs3&~24u)|(v<<3);settings_save();}
 if(hp_pending_mask&&!transport_busy()&&(!hp_retry||fm1_ms-hp_retry>=1000)){
  uint32_t slot=0;while(!(hp_pending_mask&(1u<<slot)))slot++;
  if(hp_save_native(slot,&proj_slot[slot])||!hp_hw_commit(slot,hp_pending[slot],&proj_slot[slot],0)){hp_retry=fm1_ms;ui_message("RAM: SAVE ERROR / RETRY");return;}
  hp_pending_mask&=~(1u<<slot);project_ram_set(project_ram_mask()&~(1u<<slot));hp_retry=0;ui_message("PERF PROJECT SAVED");
 }
 if(project_compat_state.hold_autosave)return;
#if CARAVEL_FORMAT2 && !CARAVEL_FX_ARCH_V2
 if(hp_as_a7_protected)return;
#endif
#if CARAVEL_FORMAT2
 if(f2_old&F2_OLD_AUTO)return;
#endif
 if(hp_pending_mask)return;                                   /* (a save waits: its loops hold the trailer buffer) */
 if(fm1_ms-hp_as_poll<250)return;hp_as_poll=fm1_ms;uint32_t sig=hp_signature();
 if(sig!=hp_as_seen||!autosave_quiet()){hp_as_seen=sig;hp_as_time=fm1_ms;return;}
 if(sig==hp_as_saved||(ui_prefs&PREF_RESTORE_OFF)||fm1_ms-hp_as_time<10000||fm1_ms-as.t<10000||(hp_retry&&fm1_ms-hp_retry<1000))return;
 proj_wire_gen++;if(!hp_capture(&hp_io)){hp_retry=fm1_ms;return;}
#if HP_SNAPSHOT_STORE
 uint8_t meta[HP_PENDING_BYTES];if(!hp_pending_pack(meta,&hp_io))return;
#else
 hp_meta_pack((uint8_t*)&hp_io.model,&hp,&hp_io.pair);const uint8_t*meta=(const uint8_t*)&hp_io.model;
#endif
#if HP_LP_KEPT
 hp_lp_take(4,sizeof hp_io.native+(hp_take(meta,2)&0x3FFFu));
#endif
 if(hp_save_native(4,&hp_io.native)||!hp_hw_commit(4,meta,&hp_io.native,0)){hp_retry=fm1_ms;return;}hp_as_saved=sig;hp_retry=0;
}
static int hp_autosave_boot(int allowed){
 hp_pending_mask=0;hp_default=hp_pref_value();for(uint32_t t=0;t<4;t++)hp_apply(t,hp_default);
 for(uint32_t slot=0;slot<4;slot++){const hp_store_t*p=hp_slot_disk(slot);if(p)proj_slot[slot]=p->native;}
#if CARAVEL_FORMAT2 && !CARAVEL_FX_ARCH_V2
 hp_as_a7_protected=flash_ok&&hp_hw_a7_autosave();
#endif
 int restored=0;const hp_store_t*p=hp_slot_disk(4);if(p&&allowed&&!(ui_prefs&PREF_RESTORE_OFF)&&proj_import(&proj_scratch,&p->native,sizeof p->native)&&!project_compat_request(&proj_scratch,4))restored=hp_restore(p);
#if HP_LP_KEPT
 if(restored)hp_lp_load(4);
#endif
 hp_as_seen=hp_as_saved=hp_signature();hp_as_time=fm1_ms;return restored;
}
#if CARAVEL_FORMAT2
/* old data in slot 0..4 (4 = the autosave) and not superseded by a record of today's generation */
static int hp_hw_old(uint32_t slot){
 hp_hw_header_t n;int has;uint32_t os=hp_hw_old_seq(slot,&has);
 if(!has)return 0;
 if(hp_hw_current(slot,&n)<0)return 1;
 return (int32_t)(os-n.seq)>0;
}
/* erase it for good: two empty records of today's generation, so that both sectors of the pair are rewritten */
static int hp_hw_erase_old(uint32_t slot){
 if(slot>4||!hp_hw_commit(slot,0,0,1)||!hp_hw_commit(slot,0,0,1))return 1;
#if !CARAVEL_FX_ARCH_V2
 if(slot==4)hp_as_a7_protected=0;
#endif
 return 0;
}
#endif
static int hp_forget(uint32_t slot){if(slot>=4)return 1;if(!hp_hw_commit(slot,0,0,1))return 1;hp_pending_mask&=~(1u<<slot);project_ram_set(project_ram_mask()&~(1u<<slot));return 0;}
