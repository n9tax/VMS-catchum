$! BUILD.COM - build VAX Catchum on OpenVMS with DEC/Compaq/VSI C.
$!
$! Usage:   @BUILD
$!          @BUILD CLEAN
$!
$! Produces:  CATCHUM.EXE  - the game
$!            CATCONF.EXE  - the terminal/keys configuration program
$!
$! Run CATCONF once to create CATCHUM.DAT for your terminal, then run CATCHUM.
$! (If CATCHUM.DAT is missing, CATCHUM still runs with VT100 defaults.)
$!
$ ON ERROR THEN GOTO FAIL
$ SET NOON
$!
$ IF P1 .EQS. "CLEAN"
$ THEN
$     IF F$SEARCH("[.SRC]*.OBJ") .NES. "" THEN DELETE/NOLOG [.SRC]*.OBJ;*
$     IF F$SEARCH("CATCHUM.EXE") .NES. "" THEN DELETE/NOLOG CATCHUM.EXE;*
$     IF F$SEARCH("CATCONF.EXE") .NES. "" THEN DELETE/NOLOG CATCONF.EXE;*
$     WRITE SYS$OUTPUT "Cleaned."
$     EXIT
$ ENDIF
$!
$ CDEF = "CC/DECC/PREFIX=ALL/INCLUDE=([.SRC])/OBJECT=[.SRC]"
$!
$ WRITE SYS$OUTPUT "Compiling game sources..."
$ 'CDEF' [.SRC]GAME.C
$ 'CDEF' [.SRC]MAZE.C
$ 'CDEF' [.SRC]TERM.C
$ 'CDEF' [.SRC]CONFIG.C
$ 'CDEF' [.SRC]SCORE.C
$ 'CDEF' [.SRC]SCOREFILE.C
$ 'CDEF' [.SRC]NOTIFY_VMS.C
$ 'CDEF' [.SRC]PLAT_VMS.C
$!
$ WRITE SYS$OUTPUT "Linking CATCHUM.EXE..."
$ LINK/EXECUTABLE=CATCHUM.EXE -
      [.SRC]GAME.OBJ, [.SRC]MAZE.OBJ, [.SRC]TERM.OBJ, -
      [.SRC]CONFIG.OBJ, [.SRC]PLAT_VMS.OBJ, -
      [.SRC]SCORE.OBJ, [.SRC]SCOREFILE.OBJ, [.SRC]NOTIFY_VMS.OBJ
$!
$ WRITE SYS$OUTPUT "Compiling configurator..."
$ 'CDEF' [.SRC]CATCONF.C
$!
$ WRITE SYS$OUTPUT "Linking CATCONF.EXE..."
$ LINK/EXECUTABLE=CATCONF.EXE [.SRC]CATCONF.OBJ, [.SRC]CONFIG.OBJ
$!
$ WRITE SYS$OUTPUT ""
$ WRITE SYS$OUTPUT "Build complete.  To play:"
$ WRITE SYS$OUTPUT "    $ RUN CATCONF      ! first time only, sets up your terminal"
$ WRITE SYS$OUTPUT "    $ RUN CATCHUM"
$ EXIT
$!
$ FAIL:
$ WRITE SYS$OUTPUT "Build FAILED (status ''$STATUS')."
$ EXIT $STATUS
