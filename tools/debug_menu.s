# Not from the original: made up for this project (see tools/debug_menu.py). A way to open the
# debug menu, which the release can't: the cheat watcher calls the empty
# CheatWatcher::checkMenuButton every frame while the menu is closed (or the debug camera is flown),
# and this replaces it. Holding A, B, L and R on port 1 builds the menu's root page (if no page is
# open yet), opens it and sets the menu state to 2 ("open"). While the menu or the debug camera
# (tools/debug_camera.s) is up, the player is "busy" (its messages 0xE and 0xD), so Jack doesn't
# react to the pad. The same as the DEBUG block of CheatWatcher::checkMenuButton in
# src/jackmain/debugmenu.cpp.
#
# In: r3 = the cheat watcher, r4 = its argument (the game), f1 = the frame time. Calls go through
# absolute addresses, so the code runs wherever it is placed.
	.text
	.globl debug_menu
debug_menu:
	stwu 1, -0x20(1)
	mflr 0
	stw 0, 0x24(1)
	stw 31, 0x1C(1)
	stw 30, 0x18(1)
	stw 29, 0x14(1)
	mr 31, 3               # the cheat watcher
	mr 30, 4               # its argument
	lwz 0, 0x0C(31)        # back from the menu or the camera (the player busy, unkC, and the
	cmpwi 0, 0             # menu state 0)? then the player gets the pad back
	beq check
	lwz 0, 0x10(31)
	cmpwi 0, 0
	bne check
	li 3, 0xD
	bl player_message
	li 0, 0
	stw 0, 0x0C(31)
check:
	li 3, 0
	lis 12, 0x8019
	ori 12, 12, 0x67A8
	mtctr 12
	bctrl                  # getPad(0): the menu reads port 1
	mr 29, 3
	lwz 0, 0x18(29)        # A (mButtons[PAD_A]) down?
	cmpwi 0, 0
	beq done
	lwz 0, 0x1C(29)        # B down?
	cmpwi 0, 0
	beq done
	lwz 0, 0x2C(29)        # L down?
	cmpwi 0, 0
	beq done
	lwz 0, 0x30(29)        # R down?
	cmpwi 0, 0
	beq done
	lwz 0, 0x64(29)        # all four locked (mLocked)? then they are still held from before
	lwz 9, 0x68(29)
	and 0, 0, 9
	lwz 9, 0x78(29)
	and 0, 0, 9
	lwz 9, 0x7C(29)
	and. 0, 0, 9
	bne done
	li 0, 1
	stw 0, 0x64(29)        # locked until released: B is also the menu's "back"
	stw 0, 0x68(29)
	stw 0, 0x78(29)
	stw 0, 0x7C(29)
	lwz 9, 0x14(31)        # mPages
	lwz 0, 0x0(9)          # mPages->mPages: begin
	lwz 11, 0x4(9)         # end
	cmpw 0, 11
	bne show               # a page is still open from last time: show it again
	li 3, 0x188            # sizeof(DebugRootPage) is 0x184
	lis 12, 0x8018
	ori 12, 12, 0xBB4C
	mtctr 12
	bctrl                  # __builtin_new
	cmpwi 3, 0
	beq done
	mr 4, 31
	mr 5, 30
	lis 12, 0x8006
	ori 12, 12, 0x2640
	mtctr 12
	bctrl                  # DebugRootPage::DebugRootPage(watcher, arg)
	lwz 9, 0x0(3)          # the argument's reference (a CountedRef passed by value)
	addi 9, 9, 1
	stw 9, 0x0(3)
	stw 3, 0x8(1)
	lwz 3, 0x14(31)
	addi 4, 1, 0x8
	lis 12, 0x8010
	ori 12, 12, 0xBFCC
	mtctr 12
	bctrl                  # MenuStack::openPage(page)
show:
	li 0, 2
	stw 0, 0x10(31)        # mMenuState = 2: open
	lwz 0, 0x0C(31)        # the player is busy while it is open
	cmpwi 0, 0
	bne done
	li 3, 0xE
	bl player_message
	li 0, 1
	stw 0, 0x0C(31)
done:
	lwz 0, 0x24(1)
	lwz 31, 0x1C(1)
	lwz 30, 0x18(1)
	lwz 29, 0x14(1)
	mtlr 0
	addi 1, 1, 0x20
	blr

# Sends the player the message r3 (0xE: busy, 0xD: no longer), if there is a player
player_message:
	stwu 1, -0x10(1)
	mflr 0
	stw 0, 0x14(1)
	stw 3, 0x8(1)          # the message: just its type
	lis 9, 0x803C
	lwz 9, 0x020C(9)       # g_sim
	lwz 3, 0xC8(9)         # g_sim->playerCritter
	cmpwi 3, 0
	beq no_player
	addi 4, 1, 0x8
	lis 12, 0x8006
	ori 12, 12, 0xB88C
	mtctr 12
	bctrl                  # Critter::handleMessage(msg): to its controller
no_player:
	lwz 0, 0x14(1)
	mtlr 0
	addi 1, 1, 0x10
	blr
