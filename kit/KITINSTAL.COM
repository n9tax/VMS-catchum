$!
$! KITINSTAL.COM - VMSINSTAL control procedure for VAX Catchum V1.0
$!
$! Invoked automatically by VMSINSTAL during:
$!     @SYS$UPDATE:VMSINSTAL CATCHUM010 <saveset-location>
$!
$! VMSINSTAL restores saveset A (this file plus the images) into the working
$! directory VMI$KWD and then calls this procedure once per phase (P1).
$!
$ SET NOON
$!
$ IF P1 .EQS. "VMI$_INSTALL"     THEN GOTO INSTALL
$ IF P1 .EQS. "VMI$_POSTINSTALL" THEN GOTO POSTINSTALL
$ EXIT VMI$_SUCCESS
$!
$!==============================================================  INSTALL  ===
$ INSTALL:
$ ON WARNING THEN GOTO FAIL
$ ON ERROR   THEN GOTO FAIL
$!
$ VMI$CALLBACK MESSAGE I CATCHUM "Installing VAX Catchum V1.0 (Pac-Man-style maze game)"
$!
$! Place the executable images into SYS$COMMON:[SYSEXE] (= SYS$SYSTEM:).
$ VMI$CALLBACK PROVIDE_IMAGE CATCHUM.EXE
$ VMI$CALLBACK PROVIDE_IMAGE CATCONF.EXE
$!
$! Place the foreign-command definitions into SYS$LIBRARY:.
$ VMI$CALLBACK PROVIDE_FILE CATCHUM_SYMBOLS.COM VMI$ROOT:[SYSLIB]
$!
$ VMI$CALLBACK SET POSTINSTALL YES
$ EXIT VMI$_SUCCESS
$!
$!==========================================================  POSTINSTALL  ===
$ POSTINSTALL:
$ VMI$CALLBACK MESSAGE I CATCHUM ""
$ VMI$CALLBACK MESSAGE I CATCHUM "VAX Catchum is installed in SYS$SYSTEM:."
$ VMI$CALLBACK MESSAGE I CATCHUM "To define the CATCHUM and CATCONF commands, add:"
$ VMI$CALLBACK MESSAGE I CATCHUM "    $ @SYS$LIBRARY:CATCHUM_SYMBOLS"
$ VMI$CALLBACK MESSAGE I CATCHUM "to SYS$MANAGER:SYLOGIN.COM (all users) or your LOGIN.COM."
$ VMI$CALLBACK MESSAGE I CATCHUM "Then:  $ CATCONF   (once, to set your terminal)   $ CATCHUM"
$ VMI$CALLBACK MESSAGE I CATCHUM ""
$ EXIT VMI$_SUCCESS
$!
$!=================================================================  FAIL  ===
$ FAIL:
$ VMI$CALLBACK MESSAGE E CATCHUM "Installation failed."
$ EXIT VMI$_FAILURE
