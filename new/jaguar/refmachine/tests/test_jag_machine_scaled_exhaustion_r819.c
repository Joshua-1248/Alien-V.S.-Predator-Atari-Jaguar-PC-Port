/* R819 — regression replacing R220's uncapped live SCBITOBJ writeback
 * assumption. The fractional phase alone remains unchanged; the object
 * must stop advancing at its final row. Synthetic cartridge.
 * Deliberately non-interlaced; scaled interlaced parity is still open. */
#include "jaguar/jag_machine.h"
#include "jaguar/object_processor.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static JagMachine m;
static uint8_t rom[0x4000];

static void check(unsigned height,unsigned vscale,unsigned remainder,
                  unsigned dwidth,unsigned raw_advances,unsigned raw_remainder)
{
    const uint32_t list=0x1000u,stop=0x1020u,src=0x1800u;
    uint64_t p0,p1,p2,after,after2;
    AvpJaguarOpScaledVerticalStep step;
    const unsigned advances=raw_advances>height?height:raw_advances;
    const unsigned final_remainder=raw_advances>height?0u:raw_remainder;
    AvpJaguarOpBitmapHeader hdr;
    memset(rom,0,sizeof rom);
    rom[0x404u]=0x00;rom[0x405u]=0x80;rom[0x406u]=0x20;
    rom[0x2000u]=0x60;rom[0x2001u]=0xfe;
    assert(jagm_init(&m,rom,sizeof rom)==0);
    p0=1u|((uint64_t)28u<<3)|((uint64_t)height<<14)|
       ((uint64_t)(stop>>3)<<24)|((uint64_t)(src>>3)<<43);
    p1=8u|((uint64_t)4u<<12)|((uint64_t)1u<<15)|
       ((uint64_t)dwidth<<18)|((uint64_t)1u<<28);
    p2=0x20u|((uint64_t)vscale<<8)|((uint64_t)remainder<<16);
    jagm_write32(&m,list,(uint32_t)(p0>>32));
    jagm_write32(&m,list+4u,(uint32_t)p0);
    jagm_write32(&m,list+8u,(uint32_t)(p1>>32));
    jagm_write32(&m,list+12u,(uint32_t)p1);
    jagm_write32(&m,list+16u,(uint32_t)(p2>>32));
    jagm_write32(&m,list+20u,(uint32_t)p2);
    jagm_write32(&m,stop,0u);jagm_write32(&m,stop+4u,4u);
    jagm_write32(&m,src,0xf800f800u);jagm_write32(&m,src+4u,0xf800f800u);
    jagm_write16(&m,0xf00020u,(uint16_t)list);
    jagm_write16(&m,0xf00022u,0u);
    jagm_write16(&m,0xf0002eu,31u); /* 32 clocks per half line */
    jagm_write16(&m,0xf0003eu,31u); /* VP+1 even: non-interlaced */
    jagm_write16(&m,0xf00046u,28u);jagm_write16(&m,0xf00048u,30u);
    jagm_write16(&m,0xf00038u,4u);
    jagm_write16(&m,0xf0003au,127u); /* disable second comparator */
    jagm_write16(&m,0xf0003cu,20u);
    jagm_write16(&m,0xf00028u,7u); /* RGB16 */
    jagm_run_frames(&m,1u);
    assert(m.frames==1u&&m.op_lines==1u&&m.op_objects==2u);
    assert(m.op_unsupported_mask==0u);
    after=((uint64_t)jagm_read32(&m,list)<<32)|jagm_read32(&m,list+4u);
    after2=((uint64_t)jagm_read32(&m,list+16u)<<32)|jagm_read32(&m,list+20u);
    assert(((after>>14)&0x3ffu)==(height>advances?height-advances:0u));
    if(((after>>43)&0x1fffffu)!=(((src>>3)+advances*dwidth)&0x1fffffu)){
        fprintf(stderr,"R819 scaled exhaustion defect: height=%u vscale=%u rem=%u "
                "advances=%u DATA actual=%06llx expected=%06x\n",
                height,vscale,remainder,advances,
                (unsigned long long)((after>>43)&0x1fffffu),
                ((src>>3)+advances*dwidth)&0x1fffffu);
        assert(0);
    }
    assert(((after2>>16)&0xffu)==final_remainder);
    hdr.type=1u;hdr.vscale=vscale;hdr.remainder=remainder;
    assert(avp_jaguar_op_scaled_vertical_step(&hdr,&step));
    assert(step.source_lines_advanced==raw_advances);
    assert(step.next_remainder==raw_remainder);
    { u32 words[6]={(u32)(p0>>32),(u32)p0,(u32)(p1>>32),(u32)p1,(u32)(p2>>32),(u32)p2},out[6];
      unsigned rows;
      assert(avp_jaguar_op_advance_bitmap_words(words,6u,out,&rows));
      assert(rows==advances);
      assert(out[0]==(u32)(after>>32)&&out[1]==(u32)after&&out[5]==(u32)after2); }
}
/* Multi-line output must stop after the terminal row, even when the
 * fractional step would keep a positive remainder in the next row. */
static void check_frame(unsigned height,unsigned scale,unsigned rem)
{
    const uint32_t list=0x1000u,stop=0x1020u,src=0x1800u;
    const uint64_t p0=1u|((uint64_t)28u<<3)|((uint64_t)height<<14)|((uint64_t)(stop>>3)<<24)|((uint64_t)(src>>3)<<43);
    const uint64_t p1=8u|((uint64_t)4u<<12)|((uint64_t)1u<<15)|((uint64_t)1u<<18)|((uint64_t)1u<<28);
    memset(rom,0,sizeof rom);rom[0x405u]=0x80u;rom[0x406u]=0x20u;rom[0x2000u]=0x60u;rom[0x2001u]=0xfeu;
    assert(jagm_init(&m,rom,sizeof rom)==0);
    jagm_write32(&m,list,(uint32_t)(p0>>32));jagm_write32(&m,list+4u,(uint32_t)p0);
    jagm_write32(&m,list+8u,(uint32_t)(p1>>32));jagm_write32(&m,list+12u,(uint32_t)p1);
    jagm_write32(&m,list+16u,0u);jagm_write32(&m,list+20u,0x20u|(scale<<8)|(rem<<16));
    jagm_write32(&m,stop,0u);jagm_write32(&m,stop+4u,4u);
    for(unsigned row=0;row<64u;row++){
        const uint32_t pixels=row<=height?0xf800f800u:0x07e007e0u;
        jagm_write32(&m,src+8u*row,pixels);jagm_write32(&m,src+8u*row+4u,pixels);
    }
    jagm_write16(&m,0xf00020u,(uint16_t)list);jagm_write16(&m,0xf00022u,0u);
    jagm_write16(&m,0xf0002eu,31u);jagm_write16(&m,0xf0003eu,63u);
    jagm_write16(&m,0xf00046u,28u);jagm_write16(&m,0xf00048u,60u);
    jagm_write16(&m,0xf00038u,4u);jagm_write16(&m,0xf0003au,127u);jagm_write16(&m,0xf0003cu,20u);
    jagm_write16(&m,0xf00028u,7u);jagm_run_frames(&m,1u);
    assert(m.frames==1u&&m.op_lines==16u&&m.op_unsupported_mask==0u);
    assert(m.frame[8u]!=0u);
    for(unsigned y=0;y<m.frame_h;y++){
        const uint32_t pix=m.frame[(size_t)y*JAGM_MAX_W+8u];
        assert(pix==0u||pix==m.frame[8u]);
    }
    assert(((jagm_read32(&m,list+20u)>>16)&255u)==0u);
    assert(((jagm_read32(&m,list+4u)>>14)&1023u)==0u);
    assert(((jagm_read32(&m,list)>>11)<<3)<=src+8u*height);
}
int main(void)
{
    check(1u, 8u, 0u,1u,4u,0u);
    check(2u, 5u, 1u,3u,7u,4u);
    check(1u, 1u, 0u,2u,32u,0u);
    check(10u,16u,16u,2u,1u,0u);
    check(3u,32u,31u,3u,1u,31u);
    check(3u,128u,0u,2u,1u,96u);
    check(3u,8u,32u,2u,0u,0u);
    check(3u,8u,255u,2u,0u,223u);
    check(1u,224u,0u,1u,1u,192u);
    check(3u,32u,0u,0u,1u,0u);
    check(1023u,32u,0u,1023u,1u,0u);
    check_frame(2u,37u,69u);
    check_frame(2u,17u,49u);
    check_frame(0u,37u,37u);
    puts("R819 bounded SCBITOBJ DATA / HEIGHT / REMAINDER PASS");
    return 0;
}
