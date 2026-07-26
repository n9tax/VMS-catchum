$ ! CATCHUM$STARTUP.COM
$ ! Defines the VAX Catchum commands.  Invoke it from SYS$MANAGER:SYLOGIN.COM
$ ! (to give the commands to every user) or from a personal LOGIN.COM:
$ !
$ !     $ @SYS$MANAGER:CATCHUM$STARTUP
$ !
$ CATCHUM == "$SYS$SYSTEM:CATCHUM.EXE"
$ CATCONF == "$SYS$SYSTEM:CATCONF.EXE"
