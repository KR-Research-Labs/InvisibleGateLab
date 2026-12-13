#include "gate.h"
#include <math.h>
#include <stdio.h>
#define REQUIRE(c) do {if(!(c)){fprintf(stderr,"failed at line %d\n",__LINE__);return 1;}}while(0)
int main(void){
 double p[G_COUNT]={0},x[20]={0},y[20],a[]={.8,.8,.4,.4,0,0};
 p[G_eps]=1e-12;p[G_beta_S]=.14;x[12]=x[13]=1;
 x[17]=x[18]=1;
 for(int h=0;h<=10;h++){
 p[G_chi_kub]=h/10.;
 p[G_gamma_P]=.14;
 REQUIRE(!gate(2,2,NULL,p,a,x,y,-1)&&y[8]==0&&y[9]==0);
 p[G_gamma_P]=nextafter(.14,1);
 REQUIRE(!gate(2,2,NULL,p,a,x,y,-1)&&y[8]>0&&y[9]>0);
 }
 p[G_gamma_P]=.1;x[9]=1;
 REQUIRE(!gate(2,2,NULL,p,a,x,y,-1)&&y[8]>0);
 p[G_gamma_P]=0;p[G_beta_S]=0;p[G_alpha_P]=1;p[G_rho_P]=1;p[G_kappa_fail]=.625;p[G_chi_kub]=0;
 for(int i=0;i<2;i++){x[i]=x[i+2]=.5;x[i+4]=1;x[i+6]=.8;x[i+8]=.2;}
 REQUIRE(!gate(2,2,NULL,p,a,x,y,-1)&&fabs(y[8]-.1872)<1e-12);
 x[0]=NAN;REQUIRE(gate(2,2,NULL,p,a,x,y,-1)!=0);
 puts("H11, V2, finite inputs OK");return 0;
}
