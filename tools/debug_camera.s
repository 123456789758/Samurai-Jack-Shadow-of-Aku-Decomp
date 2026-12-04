# Not from the original: made up for this project (see tools/debug_menu.py). A way to fly the
# debug camera, which nothing in the release creates. It replaces CheatWatcher::update's call of
# CheatWatcher::checkMenuButton (at 0x80062C08, made while the menu is closed or the camera is flown)
# and then goes on to that function itself, so it works with or without tools/debug_menu.s.
# Holding X, Y, L and R on port 1 (from the game: menu state 0) creates the camera where the
# camera in use is and sets the menu state to 1 ("the debug camera"): START leaves it (the
# release's code). While it is flown, the player is "busy" (its messages 0xE and 0xD), so Jack
# doesn't react to the pad. The same as the DEBUG block of CheatWatcher::checkMenuButton in
# src/jackmain/debugmenu.cpp. camera_guard (below) keeps the camera still while the debug menu
# is open over it.
#
# In: r3 = the cheat watcher, r4 = its argument (the game), f1 = the frame time, as for
# checkMenuButton, and LR = where that call returns to. Calls go through absolute addresses, so the
# code runs wherever it is placed.
	.text
	.globl debug_camera
debug_camera:
	stwu 1, -0x30(1)
	mflr 0
	stw 0, 0x34(1)
	stfd 31, 0x28(1)
	stw 31, 0x1C(1)
	stw 30, 0x18(1)
	stw 29, 0x14(1)
	stw 28, 0x10(1)
	mr 31, 3               # the cheat watcher
	mr 30, 4               # its argument
	fmr 31, 1              # the frame time
	lwz 0, 0x0C(31)        # back from the camera or the menu (the player busy, unkC, and the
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
	bctrl                  # getPad(0): port 1
	mr 29, 3
	lwz 0, 0x20(29)        # X (mButtons[PAD_X]) down?
	cmpwi 0, 0
	beq done
	lwz 0, 0x24(29)        # Y down?
	cmpwi 0, 0
	beq done
	lwz 0, 0x2C(29)        # L down?
	cmpwi 0, 0
	beq done
	lwz 0, 0x30(29)        # R down?
	cmpwi 0, 0
	beq done
	lwz 0, 0x6C(29)        # all four locked (mLocked)? then they are still held from before
	lwz 9, 0x70(29)
	and 0, 0, 9
	lwz 9, 0x78(29)
	and 0, 0, 9
	lwz 9, 0x7C(29)
	and. 0, 0, 9
	bne done
	li 0, 1
	stw 0, 0x6C(29)        # locked until released
	stw 0, 0x70(29)
	stw 0, 0x78(29)
	stw 0, 0x7C(29)
	lwz 0, 0x10(31)        # only from the game (mMenuState 0), not while the camera is flown
	cmpwi 0, 0
	bne done
	lis 9, 0x803C
	lwz 9, 0x020C(9)       # g_sim
	lwz 3, 0xB4(9)         # g_sim->cameraStack
	lis 12, 0x800F
	ori 12, 12, 0x681C
	mtctr 12
	bctrl                  # CameraStack::top(): the camera in use
	mr 28, 3
	li 3, 0xC8             # sizeof(DebugCamera): 0xC4, sized to a multiple of 8
	lis 12, 0x8018
	ori 12, 12, 0xBB4C
	mtctr 12
	bctrl                  # __builtin_new
	cmpwi 3, 0
	beq done
	lis 12, 0x8007
	ori 12, 12, 0x04C4
	mtctr 12
	bctrl                  # DebugCamera::DebugCamera(): goes on top of the camera stack
	stw 3, 0x18(31)        # mDebugCamera
	mr 29, 3
	cmpwi 28, 0
	beq flying
	addi 4, 28, 0x90       # where the camera in use is (mEye),
	addi 5, 28, 0x9C       # its rotation (mRotation)
	lwz 6, 0x78(28)        # and cell (mZone): the new camera starts there (it would be at
	lis 12, 0x800F         # (0, 0, 0), in no cell, and see nothing)
	ori 12, 12, 0x5B70
	mtctr 12
	bctrl                  # Camera::place(pos, rot, cell)
	mr 3, 29
	lfs 1, 0xAC(28)        # and its field of view (mFov)
	lis 12, 0x8007
	ori 12, 12, 0x0498
	mtctr 12
	bctrl                  # DebugCamera::setFov(fov)
flying:
	li 0, 1
	stw 0, 0x10(31)        # mMenuState = 1: the debug camera
	lwz 0, 0x0C(31)        # the player is busy while it is flown
	cmpwi 0, 0
	bne done
	li 3, 0xE
	bl player_message
	li 0, 1
	stw 0, 0x0C(31)
done:
	mr 3, 31               # checkMenuButton's arguments, back for it
	mr 4, 30
	fmr 1, 31
	lwz 0, 0x34(1)
	lfd 31, 0x28(1)
	lwz 31, 0x1C(1)
	lwz 30, 0x18(1)
	lwz 29, 0x14(1)
	lwz 28, 0x10(1)
	mtlr 0
	addi 1, 1, 0x30
	lis 12, 0x8006
	ori 12, 12, 0x4494
	mtctr 12
	bctr                   # on to CheatWatcher::checkMenuButton (it returns to our caller)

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

# Replaces the first instruction of the debug camera's update, DebugCamera::fn_8006F964
# (0x8006F964): while the debug menu is open (g_game->mDebugMenu's state 2), the camera doesn't
# move (the menu reads the same pad). Like the DEBUG check at the top of that update in
# src/jackmain/debugcamera.cpp. Uses r12 only, before the function has set anything up.
	.globl camera_guard
camera_guard:
	lis 12, 0x803C
	lwz 12, -0x18B4(12)    # g_game (0x803BE74C)
	cmpwi 12, 0
	beq move
	lwz 12, 0x24(12)       # mDebugMenu
	cmpwi 12, 0
	beq move
	lwz 12, 0x10(12)       # its mMenuState
	cmpwi 12, 2
	bne move
	blr                    # the menu is open: not this frame
move:
	stwu 1, -0x100(1)      # the instruction this replaces
	lis 12, 0x8006
	ori 12, 12, 0xF968
	mtctr 12
	bctr                   # on with DebugCamera::fn_8006F964
