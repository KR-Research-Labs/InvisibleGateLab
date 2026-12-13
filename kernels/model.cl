// One work item owns one destination row. Reads only the previous state.
#ifdef __OPENCL_C_VERSION__
#if FP64
#pragma OPENCL EXTENSION cl_khr_fp64 : enable
typedef double real;
#else
typedef float real;
#endif
#pragma OPENCL FP_CONTRACT OFF
#define G __global
#define ENTRY __kernel void evolve
#else
#define G
typedef double real;
#define ENTRY static void row
#endif
static inline real project(real x){
    return !isfinite(x)?x:(x<0?0:(x>1?1:x));
}
ENTRY(int n,int k,G const int *ids,G const real* par,G const real *aux,
      G const real *x,G real *y,real total
#ifndef __OPENCL_C_VERSION__
      ,int i
#endif
){
#ifdef __OPENCL_C_VERSION__
 int i=(int)get_global_id(0);
#endif
 real c=x[i],h=x[n+i],a=x[2*n+i],e=x[3*n+i],p=x[4*n+i],v=x[5*n+i],f=x[6*n+i],d=x[7*n+i];
 real r=aux[i],tau=aux[n+i],m=aux[2*n+i];
 real mu=project(m+delta_M*d),q=c*h*a*e,innovation=q*p;
 real z=0,obs=0,know=0;
 for(int b=0;b<k;++b){
   size_t slot=(size_t)i*k+b, pos=8*n+slot;
   int j=ids?ids[slot]:b;
   if(i==j){y[pos]=0;continue;}
   real w=x[pos],pj=x[4*n+j],vj=project(x[5*n+j]+gamma_V*x[6*n+j]);
   real qj=x[j]*x[n+j]*x[2*n+j]*x[3*n+j];
   z+=w;
   obs+=w*(pj*(1-lambda_V+lambda_V*vj*qj));
   know+=w*vj*x[n+j];
   real drive=alpha_hom*(1-fabs(p-pj))+alpha_att*vj*(qj*pj);
   y[pos]=project((1-delta_W)*w+(1-sigma_W*mu)*(1-w)*drive);
 }
 real den=z+eps;
 obs=den>0?obs/den:0;
 know=den>0?know/den:0;
 real social=1-obs;
 // Stable form at P=0: exact equality gamma_P=beta_S cannot create a rounding leak.
 real block=beta_S*social+mu*(1-beta_S*social);
 real learn=alpha_P*(q-kappa_fail*e*(1-q))+rho_P*(obs-tau*p);
 real growth=chi_kub*r*(p-(theta_0+eta*social))+(1-chi_kub)*learn;
 y[i]=project(c+alpha_C*e*a*(1-c)-delta_C*c*(1-e)+gamma_C*f);
 y[n+i]=project(h+(1-h)*(kappa_K*e*a+alpha_K*know)-delta_K*h+gamma_K*f);
 y[2*n+i]=project(a+alpha_A*innovation*(1-a)-delta_A*mu*a+gamma_A*f);
 y[3*n+i]=project(e+alpha_E*p*(1-e)-beta_E*e*block+gamma_E*f-delta_E*d);
 real delta=p*(1-p)*growth;
 // Separate V2-E control: linear relaxation toward local evidence.
 if(alt>0) delta=alpha_P*(q-p)+rho_P*(obs-p);
 y[4*n+i]=project(p+delta+gamma_P*f-block);
 y[5*n+i]=project((1-delta_V)*v+alpha_V*(1-mu)*(1-v)*(innovation/(1+psi_V*total))+gamma_V*f);
 y[6*n+i]=project((1-delta_Phi_pos)*f+alpha_Phi_pos*a*e*(1-mu)*(1-f));
 y[7*n+i]=project((1-delta_Phi_neg)*d+alpha_Phi_neg*(omega_M*m+omega_E*(1-e))*(1-d));
}
