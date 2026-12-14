#import <CoreText/CoreText.h>
#import <Foundation/Foundation.h>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;
struct Bitmap {
    int w, h;
    vector<unsigned char> pix;
    Bitmap(int w, int h) : w(w), h(h), pix(w * h) {}

    void save(string name) const {
        FILE *f = fopen(("work/" + name + ".pgm").c_str(), "wb");
        if (!f) {
            throw runtime_error("Cannot write " + name);
        }
        fprintf(f, "P5\n%d %d\n255\n", w, h);
        fwrite(pix.data(), 1, pix.size(), f);
        fclose(f);
    }
};
Bitmap render(NSString *text, NSString *fname, int size) {
    CTFontRef font = CTFontCreateWithName((__bridge CFStringRef)fname, size, NULL);
    NSString *resolved = CFBridgingRelease(CTFontCopyPostScriptName(font));
    if (![resolved isEqualToString:fname]) {
        NSLog(@"Missing font %@. Enable it in Font Book and retry.", fname);
        exit(1);
    }
    NSDictionary *attrs = @{
        (__bridge id)kCTFontAttributeName : (__bridge id)font,
        (__bridge id)kCTForegroundColorFromContextAttributeName : @YES
    };
    NSAttributedString *s = [[NSAttributedString alloc] initWithString:text attributes:attrs];
    CTLineRef line = CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)s);
    CGRect b = CTLineGetBoundsWithOptions(line, kCTLineBoundsUseGlyphPathBounds);
    Bitmap bmp(ceil(b.size.width) + 4, ceil(b.size.height) + 4);
    CGColorSpaceRef space = CGColorSpaceCreateDeviceGray();
    CGContextRef ctx =
        CGBitmapContextCreate(bmp.pix.data(), bmp.w, bmp.h, 8, bmp.w, space, kCGImageAlphaNone);
    CGContextSetShouldSmoothFonts(ctx, false);
    CGContextSetGrayFillColor(ctx, 1, 1);
    CGContextSetTextPosition(ctx, 2 - b.origin.x, 2 - b.origin.y);
    CTLineDraw(line, ctx);
    CGContextRelease(ctx);
    CGColorSpaceRelease(space);
    CFRelease(font);
    CFRelease(line);
    return bmp;
}
// Supplemental macOS font assets live in version-specific subdirectories.
// Register them only for this process, without installing or modifying fonts.
void registerBanglaFonts() {
    NSString *root = @"/System/Library/AssetsV2";
    NSFileManager *files = [NSFileManager defaultManager];
    for (NSString *group in [files contentsOfDirectoryAtPath:root error:nil]) {
        if (![group hasPrefix:@"com_apple_MobileAsset_Font"]) {
            continue;
        }
        NSString *folder = [root stringByAppendingPathComponent:group];
        for (NSString *asset in [files contentsOfDirectoryAtPath:folder error:nil]) {
            NSString *data = [[folder stringByAppendingPathComponent:asset]
                stringByAppendingPathComponent:@"AssetData"];
            for (NSString *file in @[ @"NovemberBanglaTraditional.ttf", @"TiroBangla.ttc" ]) {
                NSString *path = [data stringByAppendingPathComponent:file];
                if ([files fileExistsAtPath:path]) {
                    CTFontManagerRegisterFontsForURL((__bridge CFURLRef)[NSURL fileURLWithPath:path],
                                                     kCTFontManagerScopeProcess, NULL);
                }
            }
        }
    }
}
int main() {
    @autoreleasepool {
        registerBanglaFonts();
        NSString *first = @"মুনীর";
        NSString *last = @"চৌধুরী";
        NSString *maskFont = @"NovemberBanglaTraditional-Black";
        NSString *title = [NSString stringWithFormat:@"%@ %@", first, last];
        NSString *letters = @"অআইঈউএওকখগঘঙচছজঝটঠডঢণতথদধনপফবভমযরলশষসহ";
        for (NSUInteger i = 0; i < letters.length; i++) {
            NSString *ch = [letters substringWithRange:NSMakeRange(i, 1)];
            render(ch, @"KohinoorBangla-Semibold", 96).save("letter" + to_string(i));
        }
        render(title, @"TiroBangla", 210).save("title");
        render(@"১৪ ডিসেম্বর ১৯৭১", @"KohinoorBangla-Medium", 112).save("date");
        render(@"শহীদ বুদ্ধিজীবী দিবস", @"KohinoorBangla-Regular", 112).save("tribute");
        render(first, maskFont, 540).save("first");
        render(last, maskFont, 540).save("last");
    }
}
