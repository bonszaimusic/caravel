/* SPDX-License-Identifier: GPL-3.0-only */
/* Real Hall descriptors and typed IDs, independent of creative mode. */
static const param_desc_t *uxl_reverb_binding(unsigned slot,unsigned *id)
{
    switch(slot){
    case 0u:*id=FXA_HALL_SIZE;return &GP[G_RSIZE];
    case 1u:*id=FXA_HALL_DAMP;return &GP[G_RDAMP];
    case 2u:*id=FXA_REV_RETURN;return &FXA_RETURN_DESC;
    default:return 0;
    }
}
static unsigned fx_arch_ui_hall_id(unsigned id)
{
    return id==FXA_HALL_SIZE||id==FXA_HALL_DAMP||id==FXA_REV_RETURN;
}
/* SIZE/DAMP setters clear the legacy envelope flag. A temporary turn must
 * not change this flag permanently; use a normal turn for conversion. */
static unsigned fx_arch_ui_legacy_lock(unsigned id,unsigned legacy)
{
    return legacy&&(id==FXA_HALL_SIZE||id==FXA_HALL_DAMP);
}
