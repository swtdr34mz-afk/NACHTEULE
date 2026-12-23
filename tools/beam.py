import numpy as np, json
from scipy.linalg import eigh
def beam(mu,xs,n=80):  # steel cantilever (unit), spring mass = mu * beam mass at xs
    h=1/n; K=np.zeros((2*n+2,)*2); M=K.copy()
    k=np.array([[12,6*h,-12,6*h],[6*h,4*h*h,-6*h,2*h*h],[-12,-6*h,12,-6*h],[6*h,2*h*h,-6*h,4*h*h]])/h**3
    m=np.array([[156,22*h,54,-13*h],[22*h,4*h*h,13*h,-3*h*h],[54,13*h,156,-22*h],[-13*h,-3*h*h,-22*h,4*h*h]])*h/420
    for i in range(n): s=slice(2*i,2*i+4); K[s,s]+=k; M[s,s]+=m
    j=int(round(xs*n)); M[2*j,2*j]+=mu
    w,v=eigh(K[2:,2:],M[2:,2:]); return np.sqrt(w[:4]),np.vstack([np.zeros((1,4)),v[::2,:4]])
best=[]
for mu in np.linspace(0,1.2,25):
    for xs in np.linspace(.5,1,21):
        w,v=beam(mu,xs); best.append((abs(w[1]/w[0]-7.11)/7.11+abs(w[2]/w[0]-20.25)/20.25,mu,xs,w[1]/w[0],w[2]/w[0],w[3]/w[0],w[0]))
best.sort(); print('bare rod',beam(0,1)[0][1:]/beam(0,1)[0][0]); [print(np.round(b,3)) for b in best[:4]]
_,mu,xs,*_=best[0]; w,v=beam(mu,xs)
for hs in(.25,.35,.45,.55): i=int(hs*80); print('strike at',hs,'weights (strike*tip) rel mode1',np.round(v[i]*v[-1]/(v[i,0]*v[-1,0]),3))
# steel rod r=.76 mm -> length for F1 and A4
c=np.sqrt(2e11/7850)*.76e-3/2
for f in(41.2,43.65,440,2637): print(f,'Hz -> length %.1f mm'%(1e3*np.sqrt(w[0]*c/(2*np.pi*f))))
