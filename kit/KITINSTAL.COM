$ ! KITINSTAL.COM
$ ! VMSINSTAL installation procedure for VAX CATCHUM V1.0
$ !
$ ! Invoked by:  @SYS$UPDATE:VMSINSTAL CATCHUM010 device:[dir]
$ ! (where CATCHUM010.A -- built by MAKE_KIT.COM -- lives in device:[dir])
$ !
$ ! VMSINSTAL calls this procedure once per phase, passing the phase in P1.
$ !
$ IF P1 .EQS. "VMI$_INSTALL" THEN GOTO INSTALL
$ EXIT VMI$_UNSUPPORTED
$ !
$ INSTALL:
$ !
$ ! VMSINSTAL has already restored saveset A into VMI$KWD (it auto-restores
$ ! the first saveset), so we just copy the files to their destinations:
$ ! the images into SYS$COMMON:[SYSEXE], the command-setup procedure into
$ ! SYS$MANAGER:.
$ !
$ COPY/PROTECTION=(S:RWED,O:RWED,G:RE,W:RE) -
      VMI$KWD:CATCHUM.EXE          VMI$ROOT:[SYSEXE]CATCHUM.EXE
$ COPY/PROTECTION=(S:RWED,O:RWED,G:RE,W:RE) -
      VMI$KWD:CATCONF.EXE          VMI$ROOT:[SYSEXE]CATCONF.EXE
$ COPY/PROTECTION=(S:RWED,O:RWED,G:RE,W:RE) -
      VMI$KWD:CATCHUM$STARTUP.COM  VMI$ROOT:[SYSMGR]CATCHUM$STARTUP.COM
$ !
$ WRITE SYS$OUTPUT ""
$ WRITE SYS$OUTPUT "  VAX Catchum V1.0 installed:"
$ WRITE SYS$OUTPUT "    SYS$COMMON:[SYSEXE]CATCHUM.EXE   (command:  CATCHUM)"
$ WRITE SYS$OUTPUT "    SYS$COMMON:[SYSEXE]CATCONF.EXE   (command:  CATCONF)"
$ WRITE SYS$OUTPUT ""
$ WRITE SYS$OUTPUT "  To enable the CATCHUM and CATCONF commands for every"
$ WRITE SYS$OUTPUT "  user, add this line to SYS$MANAGER:SYLOGIN.COM :"
$ WRITE SYS$OUTPUT ""
$ WRITE SYS$OUTPUT "      $ @SYS$MANAGER:CATCHUM$STARTUP"
$ WRITE SYS$OUTPUT ""
$ WRITE SYS$OUTPUT "  (or run that yourself / add it to your LOGIN.COM), then:"
$ WRITE SYS$OUTPUT "      $ CATCONF     ! first time only -- choose your terminal"
$ WRITE SYS$OUTPUT "      $ CATCHUM"
$ WRITE SYS$OUTPUT ""
$ !
$ EXIT VMI$_SUCCESS
