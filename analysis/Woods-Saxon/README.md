# Compilation

simply 

 >make

Requirements: ROOT (`root-config`). Optional: GSL (`gsl-config`) for unbound states.

The makefile looks for `gsl-config`:

- **GSL found**: compiled with `-DWS_HAS_GSL`; bound states **and** unbound states
  (phase shifts, resonance energies and widths). WSCal then also lists the
  unbound states up to 10 MeV.
- **GSL not found**: bound states only (everything else is identical).
- `make NOGSL=1` forces the bound-only build even if GSL is installed.

Install GSL, e.g. `sudo apt install libgsl-dev` (Debian/Ubuntu) or `brew install gsl` (macOS).
Run `make clean` before switching between the two modes.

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
- GSL (optional, `gsl/gsl_sf_coulomb.h`): Coulomb wave functions F_L, G_L for the unbound
  states, compiled only with `-DWS_HAS_GSL`.
- RK4.h / WS.h (old Runge-Kutta shooting version, kept for reference)

# Unbound states (needs GSL)

    ws.PhaseShift(E, L, J)            // nuclear phase shift [rad] at c.m. energy E, relative to point Coulomb
    ws.CalResonances(maxL, Emax)      // fills resEnergy, resWidth, resOrbString, ...
    ws.PrintResonances();
    ws.SavePhaseShifts("phase.txt", maxL, Emin, Emax, dE);   // continuous phase shifts [deg] vs E

Method: for E > 0 the same finite-difference equation is integrated outward at fixed E
(`FDEigen::Integrate`) and matched at two radii outside the nucleus to
u = cos(d) F_L + sin(d) G_L, on h and h/2 (Richardson). The node count of u makes d
continuous in E, so arbitrarily narrow resonances are found (the energy scan is refined
where the phase changes quickly). A resonance is where d rises through pi/2;
Er and Gamma are found on h and h/2 separately and extrapolated.

- Gamma = 2/(dd/dE) at Er (observed width). Checked against an independent Numerov solver
  (WS_AI/ws.py) to better than 1e-3 for widths from 1 MeV down to 1 eV.
- For extremely narrow resonances (Gamma/Er < 1e-9) the slope is not resolvable in double
  precision; the quasi-bound (Gamow) width hbar^2 k/mu u(R)^2/(F^2+G^2)(R) is used instead
  (u normalized inside R = rCut). Both are printed. The Gamow formula is approximate
  (it omits the energy dependence of the barrier penetrability and depends on R): it is
  1-40% off where both can be compared, worse for heavy nuclei and high L. Treat those
  widths as order-of-magnitude values. Er is accurate in all cases.
- GSL's F_L, G_L are only accurate for k r >= 2 eta (beyond the s-wave Coulomb turning
  point Z e^2/E); the matching radii for protons are placed there automatically, and
  G_L under the barrier is obtained by inward Numerov from that radius.