// Compile only in build/mac-check. Exercise the real Cocoa lifecycle in our own windows.
setbuf(stdout,NULL);
__block int tick=0,phase=0;
[NSTimer scheduledTimerWithTimeInterval:.15 repeats:YES block:^(NSTimer *timer){
    if(++tick>220){fprintf(stderr,"UI timeout %s\n",app_title);exit(1);}
    if(screen.runningChild || !screen.window.isVisible)return;
    if(![screen.window makeFirstResponder:screen])exit(2);
    [screen displayIfNeeded];
    void (^key)(int) = ^(int code){
        for(int i=0;i<2;i++){
            NSEvent *e=[NSEvent keyEventWithType:i?NSEventTypeKeyUp:NSEventTypeKeyDown location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:win.windowNumber context:nil characters:@"" charactersIgnoringModifiers:@"" isARepeat:NO keyCode:code];
            if(!i)[screen keyDown:e];else [screen keyUp:e];
        }
    };
#ifdef LAUNCHER
    if(screen.ticker){fprintf(stderr,"Idle redraw\n");exit(3);}
    if(phase==0){key(36);if(!screen.runningChild)exit(4);}
    else if(phase<=5){key(124);key(36);if(!screen.runningChild)exit(5);}
    else {
        puts("Launcher restored after all six windows. No idle animation timer.");
        [timer invalidate];key(53);
    }
#elif defined(ARCADE)
    if(phase==0){if(screen.ticker)exit(6);key(36);}
    else if(phase==1){if(!screen.ticker && strcmp(app_title,"Maze Escape"))exit(7);key(124);key(36);}
    else if(phase==2){key(49);if(screen.ticker)exit(8);}
    else {printf("%s window: start, steer, action, pause, Back OK\n",app_title);[timer invalidate];key(53);}
#elif defined(ORBIT)
    if(phase==0){if(screen.ticker)exit(6);key(49);}
    else if(phase==1){if(!screen.ticker||state()!=PLAY)exit(7);key(124);}
    else if(phase==2){key(49);if(screen.ticker||state()!=PAUSED)exit(8);}
    else {puts("Orbit Break window: launch, move, pause, Back OK");[timer invalidate];key(53);}
#else
    if(phase==0){key(125);key(36);if(!screen.ticker)exit(9);}
    else if(phase>2){if(screen.ticker)exit(10);key(15);puts("Wheel Check window: turn, press, reset, Back OK");[timer invalidate];key(53);}
#endif
    phase++;
}];
