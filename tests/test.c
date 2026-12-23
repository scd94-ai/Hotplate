#include "inputs.h"
#include "ntc.h"
#include <assert.h>
#include <stdio.h>

static void switches(void)
{
    Inputs i;
    Inputs_Init(&i, 3);
    uint32_t start = UINT32_MAX-12;
    unsigned pair = S2_KEY | KNOB_KEY;
    assert(!Inputs_Update(&i,start,pair,3));
    assert(!Inputs_Update(&i,start+1,0,3));
    assert(!Inputs_Update(&i,start+2,pair,3));
    assert(!Inputs_Update(&i,start+21,pair,3));
    assert(Inputs_Update(&i,start+22,pair,3)==pair);
    assert(!Inputs_Update(&i,start+90,pair,3));
    assert(i.presses[0]==1 && i.presses[2]==1 && !i.presses[1]);
    Inputs_Update(&i,100,S3_KEY,3);
    assert(Inputs_Update(&i,120,S3_KEY,3)==S3_KEY && i.stable==S3_KEY);
    unsigned sequence[] = {2,3,2,0,1,3,1,0,2,3,0,3};
    for (unsigned j=0; j<12; ++j) {
        Inputs_Update(&i,121+j,0,sequence[j]);
        if (j==5) assert(i.steps==1);
    }
    assert(!i.steps && !i.phase);
}

static void sensor(void)
{
    int t=0;
    assert(!Ntc_DeciC(-1,&t) && !Ntc_DeciC(0,&t) && !Ntc_DeciC(4095,&t));
    assert(!Ntc_DeciC(4096,&t) && !Ntc_DeciC(2048,NULL));
    assert(Ntc_DeciC(2048,&t) && t==250);
    assert(Ntc_DeciC(355,&t) && t>=999 && t<=1001);
    assert(Ntc_DeciC(49,&t) && t>=1990 && t<=2010);
    assert(Ntc_DeciC(26,&t) && t>=2380 && t<=2420);
    int last=2501;
    for (int code=0; code<=4095; ++code) {
        bool valid=Ntc_DeciC(code,&t);
        assert(valid == (code>=23 && code<=3018));
        if (valid) {
            assert(t>=0 && t<=last);
            last=t;
        }
    }
}

int main(void)
{
    switches();
    sensor();
    puts("PASS: switches, encoder, rollover and all 4096 ADC codes");
}
