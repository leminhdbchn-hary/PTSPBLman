// Mèo Chuột cho macOS: lớp phủ trong suốt trên mọi màn hình, biểu tượng trên thanh menu, phím tắt.
// Không xin quyền gì, không đọc bàn phím, không dùng mạng.
#import <Cocoa/Cocoa.h>
#import <Carbon/Carbon.h>
#import <QuartzCore/QuartzCore.h>
#import <ServiceManagement/ServiceManagement.h>
#include <vector>
#include "loi.h"

struct Man { NSWindow *cua; CALayer *lop[2]; NSRect khung; };
static std::vector<Man> mans;

static CGFloat caoChinh() { return NSMaxY(NSScreen.screens.firstObject.frame); }
bool macChuot(int &x, int &y) {
    if (mans.empty()) return false;
    const NSPoint p = NSEvent.mouseLocation; x = (int)floor(p.x * 2); y = (int)floor((caoChinh() - p.y) * 2); return true;
}
unsigned macNut() { return (unsigned)NSEvent.pressedMouseButtons & 3; }
double macKipNhay() { return NSEvent.doubleClickInterval; }
// Hình và vị trí đổi trong cùng một lượt vẽ nên không bị giật lệch nhau
void macHinh(int lop, const uint32_t *px, int w, int h, int x, int y, uint8_t alpha) {
    CGImageRef anh = nullptr;
    if (alpha) {
        static CGColorSpaceRef mau = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        CFDataRef d = CFDataCreate(nullptr, (const UInt8 *)px, (CFIndex)w * h * 4); CGDataProviderRef p = CGDataProviderCreateWithCFData(d);
        anh = CGImageCreate(w, h, 8, 32, (size_t)w * 4, mau, (CGBitmapInfo)kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Little, p, nullptr, false, kCGRenderingIntentDefault);
        CGDataProviderRelease(p); CFRelease(d);
    }
    const NSRect r = NSMakeRect(x / 2., caoChinh() - (y + h) / 2., w / 2., h / 2.);
    [CATransaction begin]; [CATransaction setDisableActions:YES];
    for (const Man &m : mans) {
        CALayer *l = m.lop[lop - 1]; const bool co = anh && NSIntersectsRect(r, m.khung);
        l.hidden = !co; if (!co) { l.contents = nil; continue; }
        l.contents = (__bridge id)anh; l.opacity = alpha / 255.f; l.frame = NSOffsetRect(r, -m.khung.origin.x, -m.khung.origin.y);
    }
    [CATransaction commit]; CGImageRelease(anh);
}

@interface App : NSObject <NSApplicationDelegate, NSMenuDelegate>
@end
@implementation App { NSStatusItem *khay; id nhip; NSTimer *dongHo; id giuSuc; }

- (void)dungMan {
    for (Man &m : mans) [m.cua close];
    mans.clear();
    for (NSScreen *s in NSScreen.screens) {
        NSWindow *w = [[NSWindow alloc] initWithContentRect:s.frame styleMask:NSWindowStyleMaskBorderless backing:NSBackingStoreBuffered defer:NO];
        w.releasedWhenClosed = NO; w.opaque = NO; w.backgroundColor = NSColor.clearColor; w.hasShadow = NO; w.ignoresMouseEvents = YES;
        w.level = NSScreenSaverWindowLevel; w.animationBehavior = NSWindowAnimationBehaviorNone;
        w.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorStationary | NSWindowCollectionBehaviorFullScreenAuxiliary | NSWindowCollectionBehaviorIgnoresCycle;
        Man m = {w, {[CALayer layer], [CALayer layer]}, s.frame};
        NSView *v = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, s.frame.size.width, s.frame.size.height)]; v.layer = [CALayer layer]; v.wantsLayer = YES; w.contentView = v;
        for (CALayer *l : m.lop) [v.layer addSublayer:l];
        [w setFrame:s.frame display:NO]; if (!beNghi()) [w orderFrontRegardless];
        mans.push_back(m);
    }
    [self dungNhip];
}
// Đang chơi: đúng nhịp làm tươi của màn hình. Ngồi yên hoặc ngủ: 30 lần mỗi giây cho đỡ tốn pin
- (void)dungNhip {
    if (@available(macOS 14.0, *)) {
        [(CADisplayLink *)nhip invalidate]; CADisplayLink *l = [NSScreen.mainScreen displayLinkWithTarget:self selector:@selector(chay:)]; [l addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes]; nhip = l;
    } else {
        [(NSTimer *)nhip invalidate]; NSTimer *t = [NSTimer timerWithTimeInterval:1 / 60. target:self selector:@selector(chay:) userInfo:nil repeats:YES]; [NSRunLoop.mainRunLoop addTimer:t forMode:NSRunLoopCommonModes]; nhip = t;
    }
    [self chinhNhip];
}
- (void)chinhNhip {
    const BOOL cham = beNghi() || beYen();
    if (@available(macOS 14.0, *)) ((CADisplayLink *)nhip).paused = cham; else ((NSTimer *)nhip).fireDate = cham ? NSDate.distantFuture : NSDate.date;
    if (cham && !dongHo && !beNghi()) { dongHo = [NSTimer timerWithTimeInterval:1 / 30. target:self selector:@selector(chay:) userInfo:nil repeats:YES]; [NSRunLoop.mainRunLoop addTimer:dongHo forMode:NSRunLoopCommonModes]; }
    if (dongHo && (!cham || beNghi())) { [dongHo invalidate]; dongHo = nil; }
}
- (void)chay:(id)_ { const bool cu = beYen(); beNhip(); if (beYen() != cu) [self chinhNhip]; }

- (void)doiNghi:(id)_ {
    beDoiNghi(); for (Man &m : mans) if (beNghi()) [m.cua orderOut:nil]; else [m.cua orderFrontRegardless];
    khay.button.appearsDisabled = beNghi(); [self chinhNhip];
}
- (void)doiAn:(id)_ { beDoiAn(); }
- (void)doiBe:(NSMenuItem *)i { beDoi((int)i.tag); [NSUserDefaults.standardUserDefaults setInteger:beMa((int)i.tag) forKey:@"Be"]; }
- (void)doiCo:(NSMenuItem *)i { beDoiCo((int)i.tag); [NSUserDefaults.standardUserDefaults setInteger:i.tag forKey:@"Size"]; }
- (void)doiTuChay:(id)_ {
    if (@available(macOS 13.0, *)) {
        SMAppService *s = SMAppService.mainAppService; NSError *loi = nil;
        if (s.status == SMAppServiceStatusEnabled ? [s unregisterAndReturnError:&loi] : [s registerAndReturnError:&loi]) return;
        NSAlert *a = [NSAlert new]; a.messageText = @"Chưa đổi được mục tự chạy"; a.informativeText = @"Kéo Mèo Chuột vào thư mục Ứng dụng (Applications), mở lại rồi thử lần nữa."; [NSApp activateIgnoringOtherApps:YES]; [a runModal];
    }
}
- (void)menuNeedsUpdate:(NSMenu *)m {
    [m removeAllItems];
    auto them = [&](NSMenu *vao, NSString *ten, SEL viec, bool dau, NSInteger so) { NSMenuItem *i = [vao addItemWithTitle:ten action:viec keyEquivalent:@""]; i.target = self; i.state = dau ? NSControlStateValueOn : NSControlStateValueOff; i.tag = so; return i; };
    NSMenu *a = [NSMenu new], *b = [NSMenu new]; NSArray *co = @[@"Nhỏ", @"Vừa", @"To"];
    for (int i = 0; i < beSo(); i++) { const wchar_t *t = beTen(i); them(a, [[NSString alloc] initWithBytes:t length:wcslen(t) * sizeof(wchar_t) encoding:NSUTF32LittleEndianStringEncoding], @selector(doiBe:), i == beChon(), i); }
    for (int i = 0; i < 3; i++) them(b, co[i], @selector(doiCo:), i == beCo(), i);
    if (beSo() > 1) [m addItemWithTitle:@"Chọn bé" action:nil keyEquivalent:@""].submenu = a; [m addItemWithTitle:@"Kích cỡ" action:nil keyEquivalent:@""].submenu = b;
    [m addItem:NSMenuItem.separatorItem];
    if (@available(macOS 13.0, *)) them(m, @"Tự chạy khi mở máy", @selector(doiTuChay:), SMAppService.mainAppService.status == SMAppServiceStatusEnabled, 0);
    them(m, @"Ẩn bé, chỉ để bóng (nháy chuột phải 3 lần)", @selector(doiAn:), beAn(), 0);
    NSMenuItem *n = them(m, @"Tạm nghỉ", @selector(doiNghi:), beNghi(), 0); n.keyEquivalent = @"m"; n.keyEquivalentModifierMask = NSEventModifierFlagControl | NSEventModifierFlagOption;
    [m addItem:NSMenuItem.separatorItem];
    NSMenuItem *q = [m addItemWithTitle:@"Thoát" action:@selector(terminate:) keyEquivalent:@"q"]; q.target = NSApp; q.keyEquivalentModifierMask = NSEventModifierFlagControl | NSEventModifierFlagOption;
}

static OSStatus phimTat(EventHandlerCallRef, EventRef e, void *app) {
    EventHotKeyID k; GetEventParameter(e, kEventParamDirectObject, typeEventHotKeyID, nullptr, sizeof k, nullptr, &k);
    if (k.id == 2) [NSApp terminate:nil]; else [(__bridge App *)app doiNghi:nil];
    return noErr;
}
- (void)applicationDidFinishLaunching:(NSNotification *)_ {
    // mở bản khác (bản mới, bản 3 bé hoặc bản chỉ có mèo) khi còn bản đang chạy: bản đang chạy tự thoát
    for (NSString *ma in @[@"vn.meochuot.app", @"vn.meochuot.meoden"]) for (NSRunningApplication *r in [NSRunningApplication runningApplicationsWithBundleIdentifier:ma]) if (r.processIdentifier != getpid()) [r terminate];
    giuSuc = [NSProcessInfo.processInfo beginActivityWithOptions:NSActivityUserInitiatedAllowingIdleSystemSleep reason:@"Bé đang chơi"];   // để macOS không làm chậm nhịp
    NSUserDefaults *u = NSUserDefaults.standardUserDefaults; [u registerDefaults:@{@"Be": @9, @"Size": @1}];
    beBatDau([NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:@"khung"].fileSystemRepresentation, (int)[u integerForKey:@"Be"], (int)[u integerForKey:@"Size"]);

    khay = [NSStatusBar.systemStatusBar statusItemWithLength:NSSquareStatusItemLength]; NSImage *h = [NSImage imageNamed:@"meo"]; h.size = NSMakeSize(18, 18); khay.button.image = h; khay.button.toolTip = @"Mèo Chuột";
    NSMenu *m = [NSMenu new]; m.delegate = self; khay.menu = m;

    [NSEvent addGlobalMonitorForEventsMatchingMask:NSEventMaskScrollWheel | NSEventMaskLeftMouseDown | NSEventMaskRightMouseDown | NSEventMaskRightMouseUp handler:^(NSEvent *e) {
        if (e.type == NSEventTypeScrollWheel) { const double d = e.scrollingDeltaY; if (fabs(d) >= (e.hasPreciseScrollingDeltas ? 1.5 : .1) && fabs(d) > fabs(e.scrollingDeltaX)) beCuon(d > 0); }
        else beNut(e.type == NSEventTypeLeftMouseDown, e.type == NSEventTypeRightMouseDown, e.type == NSEventTypeRightMouseUp);
    }];
    EventTypeSpec loai = {kEventClassKeyboard, kEventHotKeyPressed}; InstallApplicationEventHandler(phimTat, 1, &loai, (__bridge void *)self, nullptr);
    EventHotKeyRef p; RegisterEventHotKey(kVK_ANSI_M, controlKey | optionKey, {'MEO ', 1}, GetApplicationEventTarget(), 0, &p); RegisterEventHotKey(kVK_ANSI_Q, controlKey | optionKey, {'MEO ', 2}, GetApplicationEventTarget(), 0, &p);
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(dungMan) name:NSApplicationDidChangeScreenParametersNotification object:nil];
    [self dungMan];
    if (![u boolForKey:@"DaChao"]) {
        [u setBool:YES forKey:@"DaChao"];
        NSAlert *a = [NSAlert new]; a.messageText = beSo() > 1 ? @"Bé đã ra chơi!" : @"Mèo đã ra chơi!"; a.informativeText = [NSString stringWithFormat:@"Bấm vào biểu tượng mèo trên thanh menu (góc trên bên phải) để %@.\n\nTắt hẳn: Control + Option + Q.", beSo() > 1 ? @"đổi bé, đổi cỡ" : @"đổi cỡ"]; [NSApp activateIgnoringOtherApps:YES]; [a runModal];
    }
}
@end

int main() {
    @autoreleasepool { NSApplication *a = NSApplication.sharedApplication; [a setActivationPolicy:NSApplicationActivationPolicyAccessory]; static App *d = [App new]; a.delegate = d; [a run]; }
    return 0;
}
