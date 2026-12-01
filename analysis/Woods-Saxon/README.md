# Compilation

simply 

 >make

# WSCal
WSCal is a simple calculation of the WS levels.
It only required
1) the depth (in negative)
2) radius ( not the reduced radius )
3) diffusiveness 

# WSRange 
WSRange generates range of WS energy. useful for plotting

# WSCompare
WSCompare is a simple comparison of the WS levels
It will not do parameter search 

# WSFit 
WSSearch will search parameters and find the best fit 

# WSSearch

## How to use WSSearch with parallel computation in LCRC
edit the file `ProofSlurm.sh`
and run as a batch script

# Code dependency

- FDEigen.h  (generic finite-difference eigenvalue solver for -u''/F + Veff(r) u = E u;
  Sturm-sequence bisection, h and h/2 with Richardson extrapolation, adaptive box)
- WSMatrix.h (WoodsSaxon class, inherits FDEigen: Woods-Saxon + spin-orbit + Coulomb,
  level table, wave functions, ANC with Whittaker tail). Used by WSCal, WSFit, WSCompare, WSRange.
- RK4.h / WS.h (old Runge-Kutta shooting version, kept for reference)