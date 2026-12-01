CC=g++

#all: WSCompare WSCal WSFit WSFitMC WSSearchTree WSRange WSFit2
all: WSCompare WSCal WSFit WSRange

WSFit: WSFit.cpp WSMatrix.h FDEigen.h
	$(CC) WSFit.cpp -o WSFit `root-config --cflags --glibs`
	
WSFitMC: WSFitMC.cpp WSMatrix.h FDEigen.h
	$(CC) WSFitMC.cpp -o WSFitMC `root-config --cflags --glibs`

WSFit2: WSFit2.cpp WSMatrix.h FDEigen.h
	$(CC) WSFit2.cpp -o WSFit2 `root-config --cflags --glibs`

WSCompare: WSCompare.cpp WSMatrix.h FDEigen.h matrix.h matrix.cpp
	$(CC) WSCompare.cpp -o WSCompare `root-config --cflags --glibs`

WSCal: WSCal.cpp WSMatrix.h FDEigen.h
	$(CC) WSCal.cpp -o WSCal `root-config --cflags --glibs`

WSSearchTree: WSSearchTree.cpp WSMatrix.h FDEigen.h
	$(CC) WSSearchTree.cpp -o WSSearchTree `root-config --cflags --glibs`

WSRange: WSRange.cpp WSMatrix.h FDEigen.h
	$(CC) WSRange.cpp -o WSRange `root-config --cflags --glibs`

clean: 
	rm -fv WSCompare WSCal WSFit WSSearchTree WSRange WSFit2
	rm -fv *.pcm *.d *.so
