import time,pickle,sys
from head import *; from body import *
a=head(.12); v,c,ro=finish(*a); hv,hf=hair(); B=body(.3); A=arm(.15)
pickle.dump(((v,a[1],c,ro),(hv,hf),B,A),open('hi.pkl','wb')); print(len(v),len(B[0]),len(A[0]))
