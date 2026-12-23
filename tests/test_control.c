#include "control.h"
#include <assert.h>
#include <stdio.h>

static Sample normal = {.temp=250, .valid=true, .permit=true};
static void begin(Controller *c, uint32_t t)
{
    Control_Init(c);
    assert(!Control_Step(c, t, normal));
    Sample s=normal;
    s.start=true;
    assert(Control_Step(c,t,s)==400);
}

static void expect_fault(Sample s, uint32_t dt, Fault fault)
{
    Controller c;
    begin(&c,0);
    assert(!Control_Step(&c,dt,s) && c.phase==TRIPPED && c.fault==fault);
    s=normal;
    s.start=true;
    assert(!Control_Step(&c,dt+100,s) && c.fault==fault);
}

int main(void)
{
    Controller c;
    Sample s=normal;
    s.valid=false;
    expect_fault(s,100,SENSOR);
    s=normal;
    s.temp=750;
    expect_fault(s,100,LIMIT);
    s=normal;
    s.permit=false;
    expect_fault(s,100,INTERLOCK);
    expect_fault(normal,301,LATE);
    begin(&c,0);
    for (unsigned t=100;t<=10000;t+=100) Control_Step(&c,t,normal);
    assert(c.fault==NO_RISE && !c.demand);
    begin(&c,0);
    s=normal;
    s.temp=575;
    for (unsigned t=100;t<=180000;t+=100) Control_Step(&c,t,s);
    assert(c.fault==TIMEOUT && !c.demand);
    begin(&c,0);
    s=normal;
    s.stop=s.start=true;
    assert(!Control_Step(&c,100,s) && c.phase==COOLING);

    /* A first-order virtual plate, sampled at 10 Hz across tick wrap. */
    uint32_t start=UINT32_MAX-1000u;
    begin(&c,start);
    double temp=25.0;
    bool held=false, cooled=false;
    for (unsigned ms=100; ms<=300000; ms+=100) {
        temp += 0.1 * (0.005*c.demand - 0.02*(temp-25.0));
        Sample x=normal;
        x.temp=(int)(temp*10.0+0.5);
        int duty=Control_Step(&c,start+ms,x);
        assert(duty>=0 && duty<=400 && c.fault==OK);
        if (c.phase==HOLD) held=true;
        if (c.phase==COOLING) {
            assert(held && !duty);
            cooled=true;
        }
        if (c.phase==IDLE) {
            assert(cooled && !duty);
            break;
        }
    }
    assert(held && cooled && c.phase==IDLE);
    puts("PASS: virtual plate cycle, stop, interlock and latched faults");
}
