/* SPDX-License-Identifier: GPL-3.0-only */
/* ELASTIC kept with a project: a record for every track that has ELASTIC on, behind the CAPTURE loops in the same
 * trailer (home_store_hw.c). A spring that swings for ever (RETURN INF) is kept swinging: its size is stored and a
 * load pulls it again. Any other spring comes back at rest, as it would end up anyway. Positions are not kept.
 * 36 bytes: 0x10 + track; flags (1 ROW, 2 PLAY's own springs, 4 in the background); the HOME row; the springs bound
 * (CELL: the cell); four times parameter id (u16), PULL, RETURN, RANGE, SWING, BOUNCE (u16). SWING: signed, percent of
 * the spring's travel, 0 for a spring that is not swinging for ever. For a swinging spring RETURN and BOUNCE are those of
 * the swing, not of the knob. */
#define HP_SP_TAG 0x10u
#define HP_SP_REC 36u
static uint8_t hp_sp_wait[NTRK][HP_SP_REC];   /* loaded, not bound yet: the track's engine is still changing */
static uint8_t hp_sp_pend;
static int32_t hp_sp_swing(const hp_elastic_t*e,const hp_et_t*m,hp_elastic_cfg_t cf){
 const int32_t travel=hp_elastic_limit(e,cf)*256,g=m->goal_q8;
 return m->phase&&m->return_infinite&&travel?clamp((g*100+(g<0?-travel:travel)/2)/travel,-100,100):0;
}
/* the stored swing again: a pull as from a knob, to the size it had */
static void hp_sp_pull(hp_elastic_t*e,hp_et_t*m,int32_t swing,hp_et_cfg_t tm,hp_elastic_cfg_t cf){
 if(!swing)return;
 hp_et_touch(e,m,swing<0?-1:1,fm1_ms,tm,cf);
 if(m->phase)m->goal_q8=hp_et_clamp_x(e,(swing*hp_elastic_limit(e,cf)*256+(swing<0?-50:50))/100,cf);
}
static uint32_t hp_sp_pack(uint32_t t,uint8_t*r){
 if(hp_sp_pend&(1u<<t)){memcpy(r,hp_sp_wait[t],HP_SP_REC);return HP_SP_REC;}
 const hp_elastic_p1_t*st=&hp_el1_track[t];const uint32_t row=hp_el_scope_track[t];
 if(!st->on||(!row&&st->slot>=4u))return 0;          /* (CELL armed, nothing picked yet: nothing to keep) */
 memset(r,0,HP_SP_REC);r[0]=(uint8_t)(HP_SP_TAG|t);
 r[1]=(uint8_t)((row?1u:0u)|(hp_el_free_track[t]?2u:0u)|(uxl.el_bg&(1u<<t)?4u:0u));
 r[2]=st->row;r[3]=row?hp_er_track[t].valid:st->slot;
 for(uint32_t k=0;k<HP_ER_MAX;k++){
  if(row?!(r[3]&(1u<<k)):k!=0u)continue;
  hp_et_cfg_t tm=row?hp_el_stimes[t][k]:hp_el_times_track[t];
  const hp_elastic_cfg_t cf=row?hp_el_scfg[t][k]:hp_el_cfg_track[t];
  const uint32_t id=row?hp_er_track[t].id[k]:st->id;uint8_t*q=r+4u+8u*k;
  const hp_et_t*m=row?&hp_el_row_time_track[t][k]:&hp_el_cell_time_track[t];
  const int32_t swing=hp_sp_swing(row?&hp_er_track[t].spring[k]:&st->spring,m,cf);
  /* a swing keeps the BOUNCE it was pulled with, though the knob has since moved on: that is what is heard */
  if(swing){tm.bounce=m->bounce_snapshot;tm.back=HP_ES_RETURN_INF;}
  q[0]=(uint8_t)id;q[1]=(uint8_t)(id>>8);q[2]=tm.pull;q[3]=tm.back;q[4]=cf.range;q[5]=(uint8_t)swing;
  q[6]=(uint8_t)tm.bounce;q[7]=(uint8_t)(tm.bounce>>8);
 }
 return HP_SP_REC;
}
static int hp_sp_ok(const uint8_t*r,uint32_t n){
 if(n<HP_SP_REC||(r[0]&0xF0u)!=HP_SP_TAG||(r[0]&15u)>=NTRK||(r[1]&~7u)||r[2]>=HP_ROWS)return 0;
 if((r[1]&2u)&&(r[2]!=UXL_EL_ROW||!(r[1]&1u)))return 0;   /* (PLAY's springs: only in their own row, which arming empties) */
 if(r[1]&1u?r[3]>15u:r[3]>=4u)return 0;
 for(uint32_t k=0;k<HP_ER_MAX;k++){
  if(r[1]&1u?!(r[3]&(1u<<k)):k!=0u)continue;
  const uint8_t*q=r+4u+8u*k;const uint32_t id=q[0]|(uint32_t)q[1]<<8,b=q[6]|(uint32_t)q[7]<<8,sync=hp_es_is_sync((uint16_t)b);
  if(id>=P_COUNT||q[2]>100u||q[3]>HP_ES_RETURN_INF||q[4]>100u||(int8_t)q[5]>100||(int8_t)q[5]<-100||(!sync&&(b<1u||b>HP_EC_BOUNCE_MAX))||(q[3]==HP_ES_RETURN_INF&&!sync))return 0;
 }
 return 1;
}
/* binds the record's springs to the track as it is now; a parameter the engine no longer offers is left out */
static void hp_sp_arm(uint32_t t,const uint8_t*r){
 const uint32_t row=r[1]&1u,own=r[1]&2u;uint32_t bound=0;
 hp_elastic_p1_clear_track(t);
 if(pair_member(&trk[t]))return;
 hp_el_scope_track[t]=(uint8_t)row;
 if(row)hp_er_reset(&hp_er_track[t],(uint8_t)t,r[2],trk[t].engine);
 if(own)memset(hp.track[t].cell[r[2]],0,sizeof hp.track[t].cell[r[2]]);
 for(uint32_t k=0;k<HP_ER_MAX;k++){
  if(row?!(r[3]&(1u<<k)):k!=0u)continue;
  const uint8_t*q=r+4u+8u*k;const uint32_t id=q[0]|(uint32_t)q[1]<<8,cell=row?k:r[3];
  const param_desc_t*d=track_desc(&trk[t],id);const hp_ref_t v=hp_track_ref(t,id,0);
  if(!d||!hp_elastic_p1_ref_target(v,t))continue;
  if(own)hp.track[t].cell[r[2]][cell]=v;
  else if(hp_tid(hp.track[t].cell[r[2]][cell])!=id)continue;
  if(row){
   if(!hp_er_bind(&hp_er_track[t],k,(uint16_t)id,trk[t].p[id],d->min,d->max,fm1_ms))continue;
   hp_el_stimes[t][k].pull=q[2];hp_el_stimes[t][k].back=q[3];hp_el_stimes[t][k].bounce=(uint16_t)(q[6]|(uint32_t)q[7]<<8);
   hp_el_scfg[t][k].range=q[4];uxl_el_age[t][k]=fm1_ms;
   hp_sp_pull(&hp_er_track[t].spring[k],&hp_el_row_time_track[t][k],(int8_t)q[5],hp_el_stimes[t][k],hp_el_scfg[t][k]);
   hp_er_track[t].last=(uint8_t)k;
  }else{
   hp_el1_track[t].id=(uint16_t)id;hp_el1_track[t].slot=(uint8_t)cell;
   hp_elastic_reset(&hp_el1_track[t].spring,trk[t].p[id],d->min,d->max,fm1_ms);
   hp_sp_pull(&hp_el1_track[t].spring,&hp_el_cell_time_track[t],(int8_t)q[5],hp_el_times_track[t],hp_el_cfg_track[t]);
  }
  bound++;
 }
 if(!own&&!bound){hp_elastic_p1_clear_track(t);return;}
 hp_el1_track[t].on=1u;hp_el1_track[t].track=(uint8_t)t;hp_el1_track[t].row=r[2];hp_el1_track[t].engine=trk[t].engine;
 hp_el_free_track[t]=own?1u:0u;
 uxl.el_bg=(uint8_t)((uxl.el_bg&~(1u<<t))|(r[1]&4u?1u<<t:0u));
 hp_elastic_p1_publish_track(t);
}
static void hp_sp_poll(void){
 for(uint32_t t=0;hp_sp_pend&&t<NTRK;t++)
  if((hp_sp_pend&(1u<<t))&&trk[t].engine==trk[t].eng_req){hp_sp_pend&=(uint8_t)~(1u<<t);hp_sp_arm(t,hp_sp_wait[t]);ui.force=1;}
}
static void hp_sp_take_record(const uint8_t*r){const uint32_t t=r[0]&15u;memcpy(hp_sp_wait[t],r,HP_SP_REC);hp_sp_pend|=(uint8_t)(1u<<t);}
static uint32_t hp_sp_sig(void){
 uint8_t r[HP_SP_REC];uint32_t s=0;
 for(uint32_t t=0;t<NTRK;t++)if(hp_sp_pack(t,r))s=s*16777619u^hp_hash(r,sizeof r);
 return s;
}
