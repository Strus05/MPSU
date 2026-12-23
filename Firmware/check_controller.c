#include "ain_controller.h"
#include <stdio.h>
#include <math.h>
int main(void) {
  ain_controller_initialize();
  double cycles=0;
  for(int i=0;i<10000;i++){
    int f=1+(i/137)%50;
    double m=((i/73)%91)/100.;
    ain_controller_U.fHz=f;
    ain_controller_U.m=m;
    ain_controller_step();
    double actual[]={ain_controller_Y.dA,ain_controller_Y.dB,ain_controller_Y.dC};
    for(int j=0;j<3;j++){
      double expected=.5+.5*m*sin(6.283185307179586*(cycles-j/3.));
      if(!(fabs(actual[j]-expected)<1e-8))return 1;
    }
    cycles+=f*.001;
  }
  puts("PASS 10000 steps, 3 phases");
  return 0;
}
