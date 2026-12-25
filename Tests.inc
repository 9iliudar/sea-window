#import <ImageIO/ImageIO.h>
#include <assert.h>
#undef assert
#define assert(test) do{if(!(test)){fprintf(stderr,"FAIL line %d %s\n",__LINE__,#test);exit(1);}}while(0)
static NSBitmapImageRep *raster(WindowView *v,int w){
    NSBitmapImageRep *im=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL pixelsWide:w pixelsHigh:round(w*NSHeight(v.bounds)/NSWidth(v.bounds)) bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
    NSGraphicsContext *gc=[NSGraphicsContext graphicsContextWithBitmapImageRep:im];
    [NSGraphicsContext saveGraphicsState];NSGraphicsContext.currentContext=gc;
    CGFloat z=w/NSWidth(v.bounds);
    CGContextScaleCTM(gc.CGContext,z,z);
    [v drawRect:v.bounds];[NSGraphicsContext restoreGraphicsState];
    return im;
}
static unsigned countPixels(NSBitmapImageRep *im){
    unsigned lit=0;
    for(int y=0;y<im.pixelsHigh;y++){
        unsigned char* p=im.bitmapData+im.bytesPerRow*y;
        for(int x=0;x<im.pixelsWide;x++,p+=4)if(p[0]+p[1]+p[2]>24)lit++;
    }
    return lit;
}
static NSEvent *mouse(NSWindow *panel,NSEventType t,NSPoint pt){
    return [NSEvent mouseEventWithType:t location:pt modifierFlags:0 timestamp:CACurrentMediaTime() windowNumber:panel.windowNumber context:nil eventNumber:0 clickCount:1 pressure:1];
}
static void drag(OceanApp *app,NSPoint pt,NSPoint to){
    [app.scene mouseDown:mouse(app.panel,NSEventTypeLeftMouseDown,pt)];
    [app.scene mouseDragged:mouse(app.panel,NSEventTypeLeftMouseDragged,to)];
    [app.scene mouseUp:mouse(app.panel,NSEventTypeLeftMouseUp,pt)];
}
int main(void){@autoreleasepool{
    [NSApplication sharedApplication];
    [NSApp setActivationPolicy:NSApplicationActivationPolicyProhibited];
    OceanApp *app=[OceanApp new];
    NSString *suite=[@"local.prism.qa." stringByAppendingString:NSUUID.UUID.UUIDString];
    app.prefs=[[NSUserDefaults alloc] initWithSuiteName:suite];
    NSScreen *primary=NSScreen.mainScreen;
    NSRect a=primary.visibleFrame;
    NSRect old=NSMakeRect(NSMaxX(a)-200,NSMinY(a)+20,180,180);
    [app.prefs setObject:NSStringFromRect(old) forKey:@"placement"];
    [app setUp:12345];
    assert(NSWidth(app.panel.frame)==540 && NSHeight(app.panel.frame)==180);
    assert(NSMaxX(app.panel.frame)==NSMaxX(old));
    NSMenu *ratio=[[app controls] itemWithTitle:@"横向视野"].submenu;
    assert([ratio itemWithTag:3].state==NSControlStateValueOn);
    [app widen:[ratio itemWithTag:1]];
    [app resize:[[[app controls] itemWithTitle:@"浮窗高度"].submenu itemWithTag:240]];
    assert(growth()==ORIGINAL_GROWTH);
    assert(!app.panel.canBecomeKeyWindow && app.panel.level==NSFloatingWindowLevel);
    assert(app.panel.collectionBehavior & NSWindowCollectionBehaviorCanJoinAllSpaces);
    assert(NSWidth(app.panel.frame)==240 && !app.clear && !app.through);
    NSRect prev=app.panel.frame;
    drag(app,NSMakePoint(102,102),NSMakePoint(32,202));
    assert(NSMinX(app.panel.frame)==NSMinX(prev)-70 && NSMinY(app.panel.frame)==NSMinY(prev)+100);
    drag(app,NSMakePoint(233,7),NSMakePoint(283,-43));
    assert(NSWidth(app.panel.frame)==290);
    NSMenu *m=[app controls];
    assert([m itemWithTitle:@"此刻的海窗"].submenu.numberOfItems>0);
    assert(crabLook()==RED_CLAW);
    NSMenu *styles=[m itemWithTitle:@"螃蟹品种"].submenu;
    assert(styles && styles.numberOfItems==CRAB_LOOKS+1);
    [app pause:nil];
    NSMutableSet *previews=[NSMutableSet set];
    NSMutableSet *renders=[NSMutableSet set];
    uint32_t saved=growth();
    for(int i=0;i<CRAB_LOOKS;i++){
        NSMenuItem *choice=[styles itemWithTag:i];
        assert(choice.target==app && choice.action==@selector(changeCrab:) && choice.image);
        [previews addObject:choice.image.TIFFRepresentation];
        [styles performActionForItemAtIndex:[styles indexOfItem:choice]];
        assert(crabLook()==i && app.paused && growth()==saved);
        assert([[[[app controls] itemWithTitle:@"螃蟹品种"] submenu] itemWithTag:i].state==NSControlStateValueOn);
        NSBitmapImageRep *frame=raster(app.scene,480);
        [renders addObject:[NSData dataWithBytes:frame.bitmapData length:frame.bytesPerRow*frame.pixelsHigh]];
    }
    assert(previews.count==CRAB_LOOKS && renders.count==CRAB_LOOKS);
    [app changeCrab:[styles itemWithTag:RED_CLAW]];
    [app pause:nil];
    assert([m itemWithTitle:@"漂来一片落叶"].action==@selector(nap:));
    assert([m itemWithTitle:@"生物对照图鉴"].action==@selector(fieldGuide:));
    assert([m itemWithTitle:@"唤海马"].action==@selector(summon:));
    [app resize:[[m itemWithTitle:@"浮窗高度"].submenu itemWithTag:240]];
    assert(NSWidth(app.panel.frame)==240);
    [app pin:nil];assert(app.panel.level==NSNormalWindowLevel);[app pin:nil];
    [app pass:nil];assert(app.panel.ignoresMouseEvents);[app pass:nil];assert(!app.panel.ignoresMouseEvents);
    [app pause:nil];assert(app.paused && !app.timer);[app pause:nil];
    [app glass:nil];
    NSBitmapImageRep* glass=raster(app.scene,480);
    assert([glass colorAtX:200 y:10].alphaComponent<.2);
    assert(countPixels(glass)>4000);
    [app glass:nil];
    NSBitmapImageRep* im=raster(app.scene,480);
    assert([im colorAtX:200 y:10].alphaComponent>.99);
    assert([im colorAtX:0 y:0].alphaComponent<.02);
    [app pause:nil];
    NSRect original=app.panel.frame;
    drag(app,NSMakePoint(4,62),NSMakePoint(-116,62));
    assert(NSWidth(app.panel.frame)==360 && NSHeight(app.panel.frame)==240);
    assert(NSMaxX(app.panel.frame)==NSMaxX(original));
    CGFloat left=NSMinX(app.panel.frame);
    drag(app,NSMakePoint(357,75),NSMakePoint(399,75));
    assert(NSWidth(app.panel.frame)==402 && NSMinX(app.panel.frame)==left);
    assert(NSHeight(app.panel.frame)==240 && app.paused);
    drag(app,NSMakePoint(397,75),NSMakePoint(4,75));
    assert(NSWidth(app.panel.frame)==240);
    [app widen:[ratio itemWithTag:0]];
    assert(NSWidth(app.panel.frame)==NSWidth(a)-8 && NSHeight(app.panel.frame)==240);
    NSBitmapImageRep *full=raster(app.scene,(int)NSWidth(app.scene.bounds));
    assert(full.pixelsHigh==240);
    [[full representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:@"build/wide.png" atomically:YES];
    if(NSScreen.screens.count==2){
        [app nextDisplay:nil];
        assert(app.panel.screen!=primary && NSWidth(app.panel.frame)==NSWidth(app.panel.screen.visibleFrame)-8);
        [app nextDisplay:nil];
        assert(app.panel.screen==primary && NSWidth(app.panel.frame)==NSWidth(a)-8);
    }
    [app widen:[ratio itemWithTag:3]];
    drag(app,NSMakePoint(711,9),NSMakePoint(651,29));
    assert(NSWidth(app.panel.frame)==660 && NSHeight(app.panel.frame)==220);
    [app resize:[[m itemWithTitle:@"浮窗高度"].submenu itemWithTag:240]];
    assert(NSWidth(app.panel.frame)==720 && NSHeight(app.panel.frame)==240);
    [app pause:nil];assert(!app.paused);
    beginOcean(12345,ORIGINAL_GROWTH);setOceanAspect(3);advanceOcean(35);
    im=raster(app.scene,720);
    assert(im.pixelsHigh==240);
    for(int i=0;i<3;i++){
        int lit=0;
        for(int y=0;y<180;y++)for(int x=240*i;x<240*(i+1);x++){
            unsigned char *p=im.bitmapData+y*im.bytesPerRow+x*4;
            lit+=p[0]+p[1]+p[2]>130;
        }
        assert(lit>120);
    }
    [[im representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:@"build/view.png" atomically:YES];
    // Render a long strip like the installed desktop. Check both backgrounds
    // and restore the panel size before testing the saved window placement.
    NSRect before=app.scene.frame;
    [app.scene setFrameSize:NSMakeSize(1072,180)];
    beginOcean(12345,ORIGINAL_GROWTH);setOceanAspect(1072./180);advanceOcean(35);
    [app glass:nil];
    NSBitmapImageRep *transparent=raster(app.scene,1072);
    assert([transparent colorAtX:1 y:1].alphaComponent<.2);
    [[transparent representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:@"build/glass.png" atomically:YES];
    [app glass:nil];
    NSURL *url=[NSURL fileURLWithPath:@"build/桌面海窗.gif"];
    int n=206;
    CGImageDestinationRef dst=CGImageDestinationCreateWithURL((__bridge CFURLRef)url,CFSTR("com.compuserve.gif"),n,NULL);
    NSDictionary *config=@{(__bridge NSString*)kCGImagePropertyGIFDictionary:@{(__bridge NSString*)kCGImagePropertyGIFLoopCount:@0}};
    CGImageDestinationSetProperties(dst,(__bridge CFDictionaryRef)config);
    NSDictionary *options=@{(__bridge NSString*)kCGImagePropertyGIFDictionary:@{(__bridge NSString*)kCGImagePropertyGIFDelayTime:@.04}};
    for(int j=0;j<n;++j)@autoreleasepool{
        NSBitmapImageRep *frame=raster(app.scene,1072);
        assert(countPixels(frame)>1500);
        CGImageDestinationAddImage(dst,frame.CGImage,(__bridge CFDictionaryRef)options);
        advanceOcean(1);
    }
    assert(CGImageDestinationFinalize(dst));CFRelease(dst);
    [app.scene setFrame:before];
    beginOcean(361,ORIGINAL_GROWTH);chooseCrab(CLASSIC);assert(request_ambush());advanceOcean(6);
    assert(display_mood()==1);assert(call_horse());
    assert(feed(0));assert(!feed(0));
    for(int i=0;i<9000;i++) advanceOcean(1);
    for(int i=0;i<300;i++){
        setOceanAspect(1+(i*13%37)*.5);
        advanceOcean(62);
        if(i%4==0)feed(0);
    }
    [app saveCrab];assert([app.prefs integerForKey:@"growth"]==growth());
    assert((growth()&0xffffff)>(ORIGINAL_GROWTH&0xffffff));
    [app changeCrab:[styles itemWithTag:BOXER]];
    chooseCrab(RED_CLAW);
    OceanApp *again=[OceanApp new];again.prefs=app.prefs;[again setUp:57625];
    assert(crabLook()==BOXER);
    assert((growth()&0xffffff)>(ORIGINAL_GROWTH&0xffffff) && NSEqualRects(app.panel.frame,again.panel.frame));
    fprintf(stdout,"PASS drag, resize, menu, overlay levels, hit testing, transparent and black backgrounds, %d animated frames, growth %u -> %u, restart %s\n",n,ORIGINAL_GROWTH&0xffffff,growth()&0xffffff,NSStringFromRect(again.panel.frame).UTF8String);
    [again widen:[ratio itemWithTag:1]];
    OceanApp *square=[OceanApp new];square.prefs=app.prefs;[square setUp:99];
    assert(NSWidth(square.panel.frame)==NSHeight(square.panel.frame));
    [app.prefs removePersistentDomainForName:suite];
    return 0;
}}
