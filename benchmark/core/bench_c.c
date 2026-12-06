#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microui.h>

static int checked = 1;
static float slider = 50.0f;
static float number = 1.0f;

static int text_width(mu_Font font, const char *text, int len) {
    (void) font;
    if (len < 0) { len = (int) strlen(text); }
    return len * 8;
}

static int text_height(mu_Font font) {
    (void) font;
    return 18;
}

static void draw_frame(mu_Context *ctx, mu_Rect rect, int colorid) {
    (void) ctx;
    (void) rect;
    (void) colorid;
}

static void run_frame(mu_Context *ctx, int reps) {
    static const char *text =
        "Benchmark text with a moderately long string to exercise wrapping.";

    mu_begin(ctx);
    if (mu_begin_window(ctx, "bench", mu_rect(0, 0, 800, 600))) {
        for (int i = 0; i < reps; ++i) {
            mu_layout_row(ctx, 2, (int[]) { -1, 80 }, 0);
            mu_text(ctx, text);
            mu_button(ctx, "button");

            mu_layout_row(ctx, 3, (int[]) { 120, 120, 120 }, 0);
            mu_button(ctx, "one");
            mu_button(ctx, "two");
            mu_checkbox(ctx, "check", &checked);

            mu_layout_row(ctx, 2, (int[]) { 100, -1 }, 20);
            mu_slider(ctx, &slider, 0, 100);
            mu_number(ctx, &number, 1);

            if (mu_header_ex(ctx, "section", MU_OPT_EXPANDED)) {
                mu_layout_row(ctx, 1, (int[]) { -1 }, 0);
                mu_label(ctx, "nested");
            }
        }
        mu_end_window(ctx);
    }
    mu_end(ctx);

    mu_Command *command = NULL;
    while (mu_next_command(ctx, &command)) {
        volatile int type = (int) command->type;
        (void) type;
    }
}

int main(int argc, char **argv) {
    int frames = argc > 1 ? atoi(argv[1]) : 10000;
    int reps = argc > 2 ? atoi(argv[2]) : 20;
    if (frames < 1 || reps < 1) { return 2; }

    mu_Context ctx;
    mu_init(&ctx);
    ctx.text_width = text_width;
    ctx.text_height = text_height;
    ctx.draw_frame = draw_frame;
    mu_input_mousemove(&ctx, 10000, 10000);

    for (int i = 0; i < frames; ++i) {
        run_frame(&ctx, reps);
    }

    printf("%d frames x %d reps\n", frames, reps);
    return 0;
}
