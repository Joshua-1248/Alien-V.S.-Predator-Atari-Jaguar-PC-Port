#include "../hires_aperture_r869.h"
#include <assert.h>
#include <stdio.h>
int main(int argc,char **argv){
    assert(argc==3);const unsigned w=1254,h=1254;size_t n=(size_t)w*h;
    uint8_t *rgb=calloc(n,3),*a=malloc(n);assert(rgb&&a);FILE *f=fopen(argv[1],"rb");assert(f&&fread(a,1,n,f)==n);fclose(f);
    AvpHiresApertureR869 p={0};int ok=avp_hr_explicit_profile_r870(&p,rgb,a,w,h);assert(ok==atoi(argv[2]));
    if(ok){for(unsigned x=0;x<w;x++){double lo,hi;avp_hr_edges_r869(&p,(x+0.5)/w,&lo,&hi);for(unsigned y=0;y<h;y++)assert(((128.0*(y+0.5)/h-64.0>=lo)&&(128.0*(y+0.5)/h-64.0<hi))==(a[(size_t)y*w+x]<128));}}
    free(p.edges);free(rgb);free(a);puts(ok?"PASS exact mask coverage":"PASS unsupported multiple runs safely rejected");return 0;
}
