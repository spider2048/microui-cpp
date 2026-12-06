#include <microui/command_list.hpp>
#include <microui/context.hpp>
#include <microui/pool.hpp>
#include <microui/style.hpp>

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using namespace microui;

#define CHECK(...)                                                            \
    do {                                                                      \
        if (!(__VA_ARGS__)) {                                                 \
            throw std::runtime_error("check failed: " #__VA_ARGS__);         \
        }                                                                     \
    } while (false)

int textWidth(Font, std::string_view text) {
    return static_cast<int>(text.size()) * 8;
}

int textHeight(Font) {
    return 10;
}

void configure(Context& context) {
    context.setTextWidth(textWidth);
    context.setTextHeight(textHeight);
}

std::size_t countCommands(const CommandList& commands, CommandType type) {
    std::size_t count = 0;
    for (const Command& command : commands) {
        if (command.type() == type) {
            ++count;
        }
    }
    return count;
}

void testConstants() {
    static_assert(Version == "2.02");
    static_assert(idFromLiteral("win") == 0x5ec9dd1948951d39ull);
    static_assert(idFromLiteral("win") == hashText(HashInitial, "win"));

    static_assert(Rect{0, 0, 10, 10}.contains(Vec2{9, 9}));
    static_assert(!Rect{0, 0, 10, 10}.contains(Vec2{10, 10}));
    static_assert(expand(Rect{1, 2, 3, 4}, 2) == Rect{-1, 0, 7, 8});
    static_assert(intersect(Rect{0, 0, 10, 10}, Rect{5, 5, 10, 10}) == Rect{5, 5, 5, 5});
    static_assert(clamp(11, 0, 10) == 10);
    static_assert(clamp(-1, 0, 10) == 0);

    static_assert(hasFlag(Option::AlignCenter | Option::AlignRight, Option::AlignRight));
    static_assert(!hasFlag(Option::AlignCenter, Option::AlignRight));
    static_assert(without(Option::AlignCenter | Option::AlignRight, Option::AlignCenter) ==
                  Option::AlignRight);
    static_assert(controlColor(ColorId::Button, true, false) == ColorId::ButtonFocus);
    static_assert(controlColor(ColorId::Button, false, true) == ColorId::ButtonHover);
    static_assert(controlColor(ColorId::Button, false, false) == ColorId::Button);

    static_assert(Style::makeDefault().size == Vec2{68, 10});
    static_assert(Style::makeDefault().color(ColorId::Text) == Color{230, 230, 230, 255});
}

void testIds() {
    Context context;

    const Id window = context.getId("win");
    CHECK(window != NoId);
    CHECK(context.getId("win") == window);
    CHECK(context.lastId() == window);

    const Id other = context.getId("other");
    CHECK(other != window);

    context.pushId("parent");
    const Id child = context.getId("child");
    context.popId();
    CHECK(child != NoId);
    CHECK(child != context.getId("child"));

    int value = 0;
    const Id pointerId = context.getIdForPointer(&value);
    CHECK(context.getIdForPointer(&value) == pointerId);

    Context separate;
    CHECK(separate.getId("win") == window);
}

void testPool() {
    Pool pool;
    CHECK(!pool.find(42));
    CHECK(pool.init(42, 1) == 0);
    CHECK(pool.init(43, 1) == 1);
    CHECK(pool.find(42) == 0);
    CHECK(pool.find(43) == 1);
    pool.update(0, 2);
    CHECK(pool[0].lastUpdate == 2);
    pool.clear(0);
    CHECK(!pool.find(42));
    CHECK(pool.size() == 2);
}

void testCommandList() {
    CommandList commands;
    commands.reserve(5);
    commands.emplace<RectCommand>(RectCommand{Rect{1, 2, 3, 4}, Color{5, 6, 7, 8}});
    commands.pushJump(3);
    commands.emplace<TextCommand>(TextCommand{nullptr, "skipped", Vec2{0, 0}, Color{}});
    commands.emplace<IconCommand>(IconCommand{Icon::Close, Rect{1, 1, 2, 2}, Color{}});
    commands.pushJump(NoCommand);

    std::vector<CommandType> visited;
    for (const Command& command : commands) {
        visited.push_back(command.type());
    }

    CHECK(visited.size() == 2);
    CHECK(visited[0] == CommandType::Rect);
    CHECK(visited[1] == CommandType::Icon);

    std::optional<CommandIndex> cursor;
    CHECK(commands.nextCommand(cursor)->type() == CommandType::Rect);
    CHECK(*cursor == 0);
    CHECK(commands.nextCommand(cursor)->type() == CommandType::Icon);
    CHECK(*cursor == 3);
    CHECK(commands.nextCommand(cursor) == nullptr);
}

void testFrameAndControls() {
    Context context;
    configure(context);

    context.beginFrame();
    CHECK(context.frame() == 1);
    CHECK(context.beginWindow("win", Rect{10, 20, 300, 200}));

    context.layoutRow({100, 80}, 24);
    context.label("label");
    const Result button = context.button("ok");
    CHECK(button == Result::None);

    bool checked = false;
    const Result check = context.checkbox("check", checked);
    CHECK(check == Result::None);
    CHECK(!checked);

    std::string text = "hello";
    const Result textResult = context.textbox(text);
    CHECK(textResult == Result::None);

    float value = 0.5f;
    const Result slider = context.slider(value, 0.f, 1.f, 0.25f);
    CHECK(slider == Result::None);

    float number = 10.f;
    const Result numberResult = context.number(number, 1.f);
    CHECK(numberResult == Result::None);

    CHECK(context.header("head") == Result::None);
    const Result tree = context.beginTreeNode("node", Option::Expanded);
    CHECK(hasFlag(tree, Result::Active));
    context.label("child");
    context.endTreeNode();

    CHECK(context.beginPanel("panel"));
    context.label("inpanel");
    context.endPanel();

    context.text("one two three four five six seven");
    context.endWindow();
    context.endFrame();

    CHECK(!context.commands().empty());
    CHECK(countCommands(context.commands(), CommandType::Rect) > 0);
    CHECK(countCommands(context.commands(), CommandType::Text) > 0);
    CHECK(countCommands(context.commands(), CommandType::Icon) > 0);
    CHECK(context.containers()[0].open);
    CHECK(context.lastRect().w > 0);
    CHECK(context.focus() == NoId);
}

void testTextWrapping() {
    Context context;
    configure(context);

    const std::string storage = "alpha betaIGNORED";
    context.beginFrame();
    CHECK(context.beginWindow("wrap", Rect{0, 0, 300, 200}));
    context.layoutRow({80}, 0);
    context.text(std::string_view(storage.data(), 10));
    context.endWindow();
    context.endFrame();

    bool wrappedTextFound = false;
    for (const Command& command : context.commands()) {
        if (command.type() == CommandType::Text) {
            const std::string_view text = command.as<TextCommand>().text;
            CHECK(text.find("IGNORED") == std::string::npos);
            wrappedTextFound = wrappedTextFound || text == "alpha beta";
        }
    }
    CHECK(wrappedTextFound);
}

void testPopup() {
    Context context;
    configure(context);

    context.beginFrame();
    context.openPopup("popup");
    CHECK(context.beginPopup("popup"));
    context.label("item");
    context.endPopup();
    context.endFrame();

    CHECK(!context.commands().empty());
}

void testTextEditing() {
    Context context;
    configure(context);

    std::string buffer = "hi";

    context.beginFrame();
    CHECK(context.beginWindow("edit", Rect{10, 20, 200, 100}));
    context.layoutRow({100}, 20);
    context.setFocus(context.getIdForPointer(&buffer));
    context.input().addText("!!");
    context.input().keyDown(Key::Backspace);
    context.input().keyUp(Key::Backspace);
    const Result result = context.textbox(buffer);
    context.endWindow();
    context.endFrame();

    CHECK(hasFlag(result, Result::Change));
    CHECK(buffer == "hi!");
}

void testUnlimitedCapacity() {
    Context context;
    configure(context);

    std::vector<int> widths(20, 10);
    context.beginFrame();
    CHECK(context.beginWindow("wide", Rect{0, 0, 1000, 500}));
    context.layoutRow(widths, 0);
    for (int i = 0; i < 20; ++i) {
        context.label(std::to_string(i));
    }
    float big = 1.f;
    context.layoutRow({400}, 20);
    (void) context.number(big, 0.f, "{:200.2f}");
    context.endWindow();
    context.endFrame();

    bool longTextFound = false;
    for (const Command& command : context.commands()) {
        if (command.type() == CommandType::Text &&
            command.as<TextCommand>().text.size() > 127) {
            longTextFound = true;
        }
    }
    CHECK(longTextFound);

    InputState input;
    const std::string longText(100, 'x');
    input.addText(longText);
    CHECK(input.textInput() == longText);

    Context many;
    configure(many);
    many.beginFrame();
    CHECK(many.beginWindow("many", Rect{0, 0, 1000, 1000}));
    for (int i = 0; i < 60; ++i) {
        many.layoutRow({20}, 0);
        CHECK(many.beginPanel("panel" + std::to_string(i)));
        many.label("x");
        many.endPanel();
    }
    many.endWindow();
    many.endFrame();
    CHECK(many.containers().size() > 60);
}

void testTextInputConcatenation() {
    InputState input;
    input.addText("abc");
    input.addText("def");
    CHECK(input.textInput() == "abcdef");

    input.addText("");
    CHECK(input.textInput() == "abcdef");

    // A fresh frame clears accumulated text (endFrame is driven by Context).
    InputState cleared;
    cleared.addText("abc");
    cleared.addText("");
    CHECK(cleared.textInput() == "abc");
}

void testPoolEviction() {
    Pool pool(2);
    CHECK(pool.capacity() == 2);
    CHECK(pool.init(1, 1) == 0);
    CHECK(pool.init(2, 2) == 1);

    // Full pool: the least-recently-updated item (index 0, frame 1) is
    // recycled, like upstream mu_pool_init.
    CHECK(pool.init(3, 3) == 0);
    CHECK(!pool.find(1));
    CHECK(pool.find(2) == 1);
    CHECK(pool.find(3) == 0);

    pool.update(1, 10);
    // Index 0 now holds the oldest update (frame 3), so it gets recycled.
    CHECK(pool.init(4, 11) == 0);
    CHECK(!pool.find(3));
    CHECK(pool.find(2) == 1);
    CHECK(pool.find(4) == 0);
}

void testTreeNodePairing() {
    Context context;
    configure(context);

    context.beginFrame();
    CHECK(context.beginWindow("tree", Rect{0, 0, 300, 200}));
    context.layoutRow({200}, 20);

    // Upstream convention: end only active nodes.
    CHECK(context.beginTreeNode("closed") == Result::None);
    context.label("outside");

    CHECK(hasFlag(context.beginTreeNode("open", Option::Expanded), Result::Active));
    context.label("child");
    // A collapsed node nested inside the active one is never ended.
    CHECK(context.beginTreeNode("closed-child") == Result::None);
    context.endTreeNode();

    context.endWindow();
    context.endFrame();

    // A stray endTreeNode throws instead of corrupting outer state.
    bool threw = false;
    try {
        context.endTreeNode();
    } catch (const std::logic_error&) {
        threw = true;
    }
    CHECK(threw);
}

void testErrorPaths() {
    Context context;
    configure(context);

    bool threw = false;
    try {
        context.popId();
    } catch (const std::logic_error&) {
        threw = true;
    }
    CHECK(threw);

    Context unterminated;
    configure(unterminated);
    unterminated.beginFrame();
    (void) unterminated.beginWindow("win", Rect{0, 0, 100, 100});
    threw = false;
    try {
        unterminated.endFrame();
    } catch (const std::logic_error&) {
        threw = true;
    }
    CHECK(threw);

    Context forgottenNode;
    configure(forgottenNode);
    forgottenNode.beginFrame();
    (void) forgottenNode.beginWindow("tree", Rect{0, 0, 300, 200});
    forgottenNode.layoutRow({200}, 20);
    (void) forgottenNode.beginTreeNode("open", Option::Expanded);
    threw = false;
    try {
        forgottenNode.endFrame();
    } catch (const std::logic_error&) {
        threw = true;
    }
    CHECK(threw);
}

void testExplicitIds() {
    Context context;
    configure(context);

    context.beginFrame();
    CHECK(context.beginWindow("ids", Rect{0, 0, 400, 200}));
    context.layoutRow({100, 100}, 24);

    bool checked = false;
    const Id checkId = context.getId("check");
    CHECK(context.checkbox(checkId, "check", checked) == Result::None);

    float value = 0.5f;
    const Id sliderId = context.getId("slide");
    CHECK(context.slider(sliderId, value, 0.f, 1.f, 0.25f) == Result::None);

    const Id numberId = context.getId("num");
    CHECK(context.number(numberId, value, 1.f) == Result::None);

    // Degenerate range: value clamps into [low, high] instead of turning
    // into infinities.
    float stuck = 0.25f;
    CHECK(hasFlag(context.slider(stuck, 0.5f, 0.5f), Result::Change));
    CHECK(stuck == 0.5f);

    context.endWindow();
    context.endFrame();
}

void testScrolling() {
    Context context;
    configure(context);

    for (int frame = 0; frame < 3; ++frame) {
        context.beginFrame();
        CHECK(context.beginWindow("scroll", Rect{400, 20, 120, 100}));
        context.layoutRow({50}, 100);
        context.label("tall");
        context.endWindow();
        context.endFrame();
    }

    CHECK(context.containers()[0].contentSize.y > context.containers()[0].body.h);
}

}  // namespace

int main() {
    testConstants();
    testIds();
    testPool();
    testCommandList();
    testFrameAndControls();
    testTextWrapping();
    testPopup();
    testTextEditing();
    testUnlimitedCapacity();
    testTextInputConcatenation();
    testPoolEviction();
    testTreeNodePairing();
    testErrorPaths();
    testExplicitIds();
    testScrolling();
    return 0;
}
