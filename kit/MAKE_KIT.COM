$!
$! MAKE_KIT.COM - build the VMSINSTAL saveset  CATCHUM010.A  from prebuilt images.
$!
$! Run this ON THE VAX, from the [.KIT] subdirectory, AFTER building the images:
$!     $ SET DEFAULT disk:[...VAXCATCHUM]
$!     $ @BUILD                       ! produces CATCHUM.EXE, CATCONF.EXE
$!     $ SET DEFAULT [.KIT]
$!     $ @MAKE_KIT
$!
$! Produces CATCHUM010.A, a BACKUP save set VMSINSTAL can install:
$!     $ @SYS$UPDATE:VMSINSTAL CATCHUM010 disk:[...VAXCATCHUM.KIT]
$!
$ ON ERROR THEN GOTO FAIL
$ SET NOON
$!
$ WRITE SYS$OUTPUT "Building VMSINSTAL kit CATCHUM010.A ..."
$!
$! The built images live in the parent directory ([-]).
$ IF F$SEARCH("[-]CATCHUM.EXE") .EQS. "" THEN GOTO NOIMAGES
$ IF F$SEARCH("[-]CATCONF.EXE") .EQS. "" THEN GOTO NOIMAGES
$!
$ IF F$SEARCH("CATCHUM010.A") .NES. "" THEN DELETE/NOLOG CATCHUM010.A;*
$!
$ BACKUP -
    KITINSTAL.COM, CATCHUM_SYMBOLS.COM, CATCHUM.RELEASE_NOTES, -
    [-]CATCHUM.EXE, [-]CATCONF.EXE -
    CATCHUM010.A /SAVE_SET /INTERCHANGE
$!
$ WRITE SYS$OUTPUT ""
$ WRITE SYS$OUTPUT "Created save set:  CATCHUM010.A"
$ WRITE SYS$OUTPUT "Install it with:"
$ WRITE SYS$OUTPUT "    $ @SYS$UPDATE:VMSINSTAL CATCHUM010 ''F$ENVIRONMENT(""DEFAULT"")'"
$ EXIT
$!
$ NOIMAGES:
$ WRITE SYS$OUTPUT "*** Build the images first:  SET DEFAULT [-] then @BUILD ***"
$ EXIT
$!
$ FAIL:
$ WRITE SYS$OUTPUT "MAKE_KIT failed (status ''$STATUS')."
$ EXIT $STATUS
