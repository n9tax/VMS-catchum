$ ! MAKE_KIT.COM -- assemble the VAX Catchum VMSINSTAL kit saveset CATCHUM010.A
$ !
$ ! Run this ON THE VAX from the [.KIT] subdirectory, AFTER building the images:
$ !     $ SET DEFAULT disk:[...VAXCATCHUM]
$ !     $ @BUILD                 ! produces CATCHUM.EXE, CATCONF.EXE
$ !     $ SET DEFAULT [.KIT]
$ !     $ @MAKE_KIT
$ !
$ ! Produces CATCHUM010.A, which installs with:
$ !     $ @SYS$UPDATE:VMSINSTAL CATCHUM010 <this-directory>
$ !
$ on error then goto fail
$ !
$ kit = "CATCHUM010"
$ !
$ ! Bring the freshly-built images (in the parent directory) in here so the
$ ! save set holds them by their bare names.
$ if f$search("[-]CATCHUM.EXE") .eqs. "" then goto noimages
$ if f$search("[-]CATCONF.EXE") .eqs. "" then goto noimages
$ copy [-]CATCHUM.EXE CATCHUM.EXE
$ copy [-]CATCONF.EXE CATCONF.EXE
$ !
$ ! Verify the control files are here too.
$ if f$search("KITINSTAL.COM")       .eqs. "" then goto nocontrol
$ if f$search("CATCHUM$STARTUP.COM") .eqs. "" then goto nocontrol
$ !
$ if f$search("''kit'.A") .nes. "" then delete 'kit'.A;*
$ !
$ write sys$output "Building saveset ''kit'.A ..."
$ ! /BLOCK_SIZE=2048 is what VMSINSTAL expects; the BACKUP disk default
$ ! (32256) makes VMSINSTAL misframe the saveset (INVBLKSIZE / CRC errors).
$ backup KITINSTAL.COM,CATCHUM$STARTUP.COM,CATCHUM.EXE,CATCONF.EXE -
      'kit'.A/SAVE_SET/BLOCK_SIZE=2048/LOG
$ !
$ ! The copied images were only needed for the save set.
$ delete CATCHUM.EXE;*,CATCONF.EXE;*
$ !
$ write sys$output ""
$ write sys$output "Kit built:  ''f$environment("DEFAULT")'''kit'.A"
$ write sys$output "Install with:"
$ write sys$output "  $ @SYS$UPDATE:VMSINSTAL ''kit' ''f$environment("DEFAULT")'"
$ exit
$ !
$ noimages:
$ write sys$output "*** Build the images first:  SET DEFAULT [-] then @BUILD ***"
$ exit
$ !
$ nocontrol:
$ write sys$output "*** KITINSTAL.COM / CATCHUM$STARTUP.COM missing from this directory ***"
$ exit
$ !
$ fail:
$ write sys$output "*** KIT BUILD FAILED (status ''$status') ***"
$ exit $status
