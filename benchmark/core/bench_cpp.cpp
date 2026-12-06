#include <cstdlib>
#include <iostream>
#include <string_view>

#include <microui/command_list.hpp>
#include <microui/common.hpp>
#include <microui/context.hpp>

using namespace microui;

namespace {

bool checked = true;
Real slider = 50.0f;
Real number = 1.0f;

void runFrame(Context& context, int reps) {
    constexpr std::string_view text =
        "Benchmark text with a moderately long string to exercise wrapping.";

    context.beginFrame();
    if (context.beginWindow("bench", Rect{0, 0, 800, 600})) {
        for (int i = 0; i < reps; ++i) {
            context.layoutRow({-1, 80}, 0);
            context.text(text);
            (void) context.button("button");

            context.layoutRow({120, 120, 120}, 0);
            (void) context.button("one");
            (void) context.button("two");
            (void) context.checkbox("check", checked);

            context.layoutRow({100, -1}, 20);
            (void) context.slider(slider, 0.0f, 100.0f, 0.0f);
            (void) context.number(number, 1.0f);

            if (hasFlag(context.header("section", Option::Expanded), Result::Active)) {
                context.layoutRow({-1}, 0);
                context.label("nested");
            }
        }
        context.endWindow();
    }
    context.endFrame();

    for (const Command& command : context.commands()) {
        volatile int type = static_cast<int>(command.type());
        (void) type;
    }
}

}  // namespace

int main(int argc, char** argv) {
    const int frames = argc > 1 ? std::atoi(argv[1]) : 10000;
    const int reps = argc > 2 ? std::atoi(argv[2]) : 20;
    if (frames < 1 || reps < 1) {
        return 2;
    }

    Context context;
    context.setTextWidth([](Font, std::string_view value) {
        return static_cast<int>(value.size()) * 8;
    });
    context.setTextHeight([](Font) { return 18; });
    context.setDrawFrame([](Context&, Rect, ColorId) {});
    context.input().mouseMove(10000, 10000);

    for (int i = 0; i < frames; ++i) {
        runFrame(context, reps);
    }

    std::cout << frames << " frames x " << reps << " reps\n";
    return 0;
}
