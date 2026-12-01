CC=g++

#=== GSL (optional): unbound states (phase shifts, resonances) need the GSL Coulomb
#    wave functions. Without GSL only bound states are compiled.
#    Force a bound-only build with:  make NOGSL=1
GSL_CONFIG := $(shell command -v gsl-config 2>/dev/null)
ifeq ($(NOGSL),1)
  GSL_CONFIG :=
endif
ifneq ($(GSL_CONFIG),)
  GSLFLAGS := -DWS_HAS_GSL $(shell gsl-config --cflags) $(shell gsl-config --libs)
  $(info GSL $(shell gsl-config --version) found: building with unbound-state support (phase shifts, resonances))
else
  GSLFLAGS :=
  $(info GSL not found (or NOGSL=1): building bound states only)
endif

#all: WSCompare WSCal WSFit WSFitMC WSSearchTree WSRange WSFit2
all: WSCompare WSCal WSFit WSRange

WSFit: WSFit.cpp WSMatrix.h FDEigen.h
	$(CC) WSFit.cpp -o WSFit `root-config --cflags --glibs` $(GSLFLAGS)

WSFitMC: WSFitMC.cpp WSMatrix.h FDEigen.h
	$(CC) WSFitMC.cpp -o WSFitMC `root-config --cflags --glibs` $(GSLFLAGS)

WSFit2: WSFit2.cpp WSMatrix.h FDEigen.h
	$(CC) WSFit2.cpp -o WSFit2 `root-config --cflags --glibs` $(GSLFLAGS)

WSCompare: WSCompare.cpp WSMatrix.h FDEigen.h matrix.h matrix.cpp
	$(CC) WSCompare.cpp -o WSCompare `root-config --cflags --glibs` $(GSLFLAGS)

WSCal: WSCal.cpp WSMatrix.h FDEigen.h
	$(CC) WSCal.cpp -o WSCal `root-config --cflags --glibs` $(GSLFLAGS)

WSSearchTree: WSSearchTree.cpp WSMatrix.h FDEigen.h
	$(CC) WSSearchTree.cpp -o WSSearchTree `root-config --cflags --glibs` $(GSLFLAGS)

WSRange: WSRange.cpp WSMatrix.h FDEigen.h
	$(CC) WSRange.cpp -o WSRange `root-config --cflags --glibs` $(GSLFLAGS)

clean:
	rm -fv WSCompare WSCal WSFit WSSearchTree WSRange WSFit2
	rm -fv *.pcm *.d *.so
