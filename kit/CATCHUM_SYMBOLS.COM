$!
$! CATCHUM_SYMBOLS.COM - define the VAX Catchum foreign commands.
$!
$! Add   $ @SYS$LIBRARY:CATCHUM_SYMBOLS   to SYS$MANAGER:SYLOGIN.COM (for all
$! users) or to your own LOGIN.COM.
$!
$ CATCHUM == "$SYS$SYSTEM:CATCHUM.EXE"
$ CATCONF == "$SYS$SYSTEM:CATCONF.EXE"
