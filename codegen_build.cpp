// include/codegen/codegen_build.cpp
// Paper6 — 代码生成构建器实现（所有控件）

#include <windows.h>
#include <commctrl.h>
#include <functional>
#include <sstream>
#include "codegen_build.hpp"

namespace Paper6
{

    CodeGenerator::CodeGenerator(const ReplacementTable &t, std::stringstream &out,
                                 std::stringstream &imp, int &indent)
        : CodeGeneratorCore(out, imp, indent), table(t) {}

    // debug 模式：在生成的语句前后插入日志和断点辅助代码
    void CodeGenerator::addDebugLine(const std::string &line)
    {
        if (!debugMode)
        {
            addLine(line);
            return;
        }
        // debug 模式下，在原语句前插入调试注释
        addLine("// [DEBUG] " + line);
        addLine(line);
    }

    int CodeGenerator::getControlId(const std::string &name)
    {
        auto it = controlIds.find(name);
        if (it != controlIds.end())
            return it->second;
        int id = ++controlIdCounter;
        controlIds[name] = id;
        return id;
    }

    std::string CodeGenerator::colorToRGB(const std::string &hexColor)
    {
        if (hexColor.empty() || hexColor[0] != '#')
            return hexColor;
        std::string hex = hexColor.substr(1);
        if (hex.length() == 6)
        {
            int r = std::stoi(hex.substr(0, 2), nullptr, 16);
            int g = std::stoi(hex.substr(2, 2), nullptr, 16);
            int b = std::stoi(hex.substr(4, 2), nullptr, 16);
            return "RGB(" + std::to_string(r) + ", " + std::to_string(g) + ", " + std::to_string(b) + ")";
        }
        return hexColor;
    }

    // pslib 函数体已经是合法 C++ 代码，直接嵌入，只做参数类型映射。
    std::string CodeGenerator::generateFunctionCode(const FunctionEntry &entry)
    {
        std::string returnType = (entry.returnType == "value") ? "Value" : entry.returnType;
        std::string code = returnType + " " + entry.name + "(";
        for (size_t i = 0; i < entry.paramNames.size(); i++)
        {
            if (i > 0)
                code += ", ";
            std::string paramType = (entry.paramTypes[i] == "value") ? "Value" : entry.paramTypes[i];
            code += paramType + " " + entry.paramNames[i];
        }
        code += ") {\n";
        // body 可能是多行，每行缩进
        std::istringstream stream(entry.body);
        std::string line;
        while (std::getline(stream, line))
            code += "    " + line + "\n";
        code += "}\n\n";
        return code;
    }

    void CodeGenerator::emitCreateWindow(const std::string &ctrlName,
                                         const std::string &className,
                                         const std::string &text,
                                         DWORD style,
                                         int x, int y, int w, int h,
                                         int id)
    {
        addLine("// Control: " + ctrlName);
        addLine("h_" + ctrlName + " = CreateWindowExA(");
        addLine("    0, \"" + className + "\", utf8_to_acp(\"" + escapeString(text) + "\").c_str(),");
        addLine("    " + std::to_string(style) + ", " +
                std::to_string(x) + ", " + std::to_string(y) + ", " +
                std::to_string(w) + ", " + std::to_string(h) + ",");
        addLine("    hMainWnd, (HMENU)" + std::to_string(id) + ", hInst, NULL);");
        addLine("");
    }

    void CodeGenerator::generateComponent(const Component *comp)
    {
        if (!comp)
            return;

        int x = 0, y = 0, w = 100, h = 30;
        std::string text = "";
        std::string color = "";
        std::string bgColor = "";
        bool checked = false;
        std::string group = "";
        std::vector<std::string> items;
        int minVal = 0, maxVal = 100, posVal = 0;
        std::string picturePath = "";
        std::vector<std::pair<std::string, std::string>> menuItems;
        std::string winClass = "BUTTON";

        for (const auto &p : comp->props)
        {
            if (!p.value)
                continue;
            if (auto *lit = dynamic_cast<LiteralExpr *>(p.value.get()))
            {
                Value val = lit->value;
                if (p.name == "x")
                    x = val.asInt();
                else if (p.name == "y")
                    y = val.asInt();
                else if (p.name == "width")
                    w = val.asInt();
                else if (p.name == "height")
                    h = val.asInt();
                else if (p.name == "text")
                    text = val.asString();
                else if (p.name == "color")
                {
                    if (val.isString())
                        color = val.asString();
                    else if (val.isColor())
                        color = val.asColor();
                }
                else if (p.name == "background")
                {
                    if (val.isString())
                        bgColor = val.asString();
                    else if (val.isColor())
                        bgColor = val.asColor();
                }
                else if (p.name == "checked")
                    checked = val.asBool();
                else if (p.name == "group")
                    group = val.asString();
                else if (p.name == "min")
                    minVal = val.asInt();
                else if (p.name == "max")
                    maxVal = val.asInt();
                else if (p.name == "value")
                    posVal = val.asInt();
                else if (p.name == "src")
                    picturePath = val.asString();
            }
            if (auto *arr = dynamic_cast<ArrayExpr *>(p.value.get()))
            {
                if (p.name == "items")
                {
                    for (const auto &elem : arr->elements)
                    {
                        if (auto *lit = dynamic_cast<LiteralExpr *>(elem.get()))
                        {
                            items.push_back(lit->value.asString());
                        }
                    }
                }
                if (p.name == "menu")
                {
                    // menu 格式: {"文件", "打开", "保存", "退出"}
                    for (size_t i = 0; i < arr->elements.size(); i += 2)
                    {
                        if (auto *lit = dynamic_cast<LiteralExpr *>(arr->elements[i].get()))
                        {
                            std::string label = lit->value.asString();
                            std::string cmd = "";
                            if (i + 1 < arr->elements.size())
                            {
                                if (auto *lit2 = dynamic_cast<LiteralExpr *>(arr->elements[i + 1].get()))
                                {
                                    cmd = lit2->value.asString();
                                }
                            }
                            menuItems.push_back({label, cmd});
                        }
                    }
                }
                // 对于 menu 类型组件，items 属性也用于填充菜单项
                if (comp->type == "menu" && p.name == "items")
                {
                    for (const auto &elem : arr->elements)
                    {
                        if (auto *lit = dynamic_cast<LiteralExpr *>(elem.get()))
                        {
                            menuItems.push_back({lit->value.asString(), ""});
                        }
                    }
                }
            }
        }

        DWORD style = WS_CHILD | WS_VISIBLE;
        int id = getControlId(comp->name);
        std::string displayText = text;
        if (displayText.empty() && (comp->type == "checkbox" || comp->type == "radio" || comp->type == "button"))
        {
            displayText = comp->name;
        }

        // ==================== checkbox ====================
        if (comp->type == "checkbox")
        {
            style |= BS_AUTOCHECKBOX;
            if (checked)
                style |= BST_CHECKED;
            emitCreateWindow(comp->name, "BUTTON", displayText, style, x, y, w, h, id);
            return;
        }

        // ==================== radio ====================
        if (comp->type == "radio")
        {
            style |= BS_AUTORADIOBUTTON | WS_TABSTOP;
            if (checked)
                style |= BST_CHECKED;
            if (!group.empty())
                radioGroups[group] = comp->name;
            emitCreateWindow(comp->name, "BUTTON", displayText, style, x, y, w, h, id);
            return;
        }

        // ==================== button ====================
        if (comp->type == "button")
        {
            style |= BS_PUSHBUTTON;
            emitCreateWindow(comp->name, "BUTTON", displayText, style, x, y, w, h, id);
            return;
        }

        // ==================== text ====================
        if (comp->type == "text")
        {
            style |= SS_LEFT;
            emitCreateWindow(comp->name, "STATIC", text, style, x, y, w, h, id);
            return;
        }

        // ==================== entry ====================
        if (comp->type == "entry")
        {
            style |= ES_LEFT | ES_AUTOHSCROLL | WS_BORDER;
            emitCreateWindow(comp->name, "EDIT", text, style, x, y, w, h, id);
            return;
        }

        // ==================== textarea ====================
        if (comp->type == "textarea")
        {
            style |= ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_WANTRETURN | WS_BORDER;
            emitCreateWindow(comp->name, "EDIT", text, style, x, y, w, h, id);
            return;
        }

        // ==================== panel ====================
        if (comp->type == "panel")
        {
            style |= SS_LEFT;
            emitCreateWindow(comp->name, "STATIC", "", style, x, y, w, h, id);
            return;
        }

        // ==================== group ====================
        if (comp->type == "group")
        {
            style |= BS_GROUPBOX;
            emitCreateWindow(comp->name, "BUTTON", text, style, x, y, w, h, id);
            return;
        }

        // ==================== listbox ====================
        if (comp->type == "listbox")
        {
            style |= LBS_NOTIFY | WS_BORDER | WS_VSCROLL | LBS_STANDARD;
            emitCreateWindow(comp->name, "LISTBOX", "", style, x, y, w, h, id);
            // 添加项目
            for (const auto &item : items)
            {
                addLine("SendMessageA(h_" + comp->name + ", LB_ADDSTRING, 0, (LPARAM)utf8_to_acp(\"" + escapeString(item) + "\").c_str());");
            }
            // 选中第一项
            if (!items.empty())
            {
                addLine("SendMessageA(h_" + comp->name + ", LB_SETCURSEL, 0, 0);");
            }
            addLine("");
            return;
        }

        // ==================== combobox ====================
        if (comp->type == "combobox")
        {
            style |= CBS_DROPDOWN | CBS_HASSTRINGS | WS_VSCROLL;
            emitCreateWindow(comp->name, "COMBOBOX", "", style, x, y, w, h, id);
            for (const auto &item : items)
            {
                addLine("SendMessageA(h_" + comp->name + ", CB_ADDSTRING, 0, (LPARAM)utf8_to_acp(\"" + escapeString(item) + "\").c_str());");
            }
            if (!items.empty())
            {
                addLine("SendMessageA(h_" + comp->name + ", CB_SETCURSEL, 0, 0);");
            }
            addLine("");
            return;
        }

        // ==================== slider ====================
        if (comp->type == "slider")
        {
            winClass = "msctls_trackbar32";
            style |= TBS_AUTOTICKS | WS_TABSTOP;
            emitCreateWindow(comp->name, winClass, "", style, x, y, w, h, id);
            addLine("SendMessageA(h_" + comp->name + ", TBM_SETRANGE, TRUE, MAKELPARAM(" + std::to_string(minVal) + ", " + std::to_string(maxVal) + "));");
            addLine("SendMessageA(h_" + comp->name + ", TBM_SETPOS, TRUE, " + std::to_string(posVal) + ");");
            addLine("");
            return;
        }

        // ==================== progress ====================
        if (comp->type == "progress")
        {
            winClass = "msctls_progress32";
            style |= PBS_SMOOTH;
            emitCreateWindow(comp->name, winClass, "", style, x, y, w, h, id);
            addLine("SendMessageA(h_" + comp->name + ", PBM_SETRANGE, 0, MAKELPARAM(0, 100));");
            addLine("SendMessageA(h_" + comp->name + ", PBM_SETPOS, " + std::to_string(posVal) + ", 0);");
            addLine("");
            return;
        }

        // ==================== picture ====================
        if (comp->type == "picture")
        {
            style |= SS_BITMAP | SS_CENTERIMAGE;
            emitCreateWindow(comp->name, "STATIC", "", style, x, y, w, h, id);
            if (!picturePath.empty())
            {
                addLine("HBITMAP hBmp_" + comp->name + " = (HBITMAP)LoadImageA(NULL, \"" + escapeString(picturePath) + "\", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);");
                addLine("if (hBmp_" + comp->name + ") {");
                addLine("    SendMessageA(h_" + comp->name + ", STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hBmp_" + comp->name + ");");
                addLine("}");
            }
            addLine("");
            return;
        }

        // ==================== menu ====================
        if (comp->type == "menu")
        {
            addLine("// Menu: " + comp->name);
            addLine("HMENU hMenu_" + comp->name + " = CreateMenu();");
            // 生成菜单项
            for (const auto &item : menuItems)
            {
                if (item.first == "|")
                {
                    addLine("AppendMenuA(hMenu_" + comp->name + ", MF_SEPARATOR, 0, NULL);");
                }
                else
                {
                    int cmdId = getControlId(comp->name + "_" + item.first);
                    addLine("AppendMenuA(hMenu_" + comp->name + ", MF_STRING, " + std::to_string(cmdId) + ", \"" + escapeString(item.first) + "\");");
                }
            }
            addLine("SetMenu(hMainWnd, hMenu_" + comp->name + ");");
            addLine("");
            return;
        }

        // ==================== status ====================
        if (comp->type == "status")
        {
            winClass = "msctls_statusbar32";
            style |= SBARS_SIZEGRIP;
            emitCreateWindow(comp->name, winClass, "", style, x, y, w, h, id);
            addLine("SendMessageA(h_" + comp->name + ", SB_SETTEXT, 0, (LPARAM)utf8_to_acp(\"" + escapeString(text) + "\").c_str());");
            addLine("");
            return;
        }

        // ==================== canvas ====================
        if (comp->type == "canvas")
        {
            style |= SS_OWNERDRAW;
            emitCreateWindow(comp->name, "STATIC", "", style, x, y, w, h, id);
            // 添加自定义绘制支持
            addLine("// Canvas: " + comp->name + " requires WM_DRAWITEM handling");
            addLine("");
            return;
        }

        // ==================== timer ====================
        if (comp->type == "timer")
        {
            // timer 不是窗口控件，在脚本中通过 SetTimer 使用
            addLine("// Timer: " + comp->name + " (use SetTimer in script)");
            addLine("");
            return;
        }

        // ==================== tab ====================
        if (comp->type == "tab")
        {
            winClass = "SysTabControl32";
            style |= TCS_TABS | TCS_MULTILINE | WS_BORDER;
            emitCreateWindow(comp->name, winClass, "", style, x, y, w, h, id);
            // 添加 tab 页面
            for (const auto &item : items)
            {
                addLine("TCITEMA tci_" + comp->name + "_" + std::to_string(items.size()) + " = {0};");
                addLine("tci_" + comp->name + "_" + std::to_string(items.size()) + ".mask = TCIF_TEXT;");
                addLine("tci_" + comp->name + "_" + std::to_string(items.size()) + ".pszText = utf8_to_acp(\"" + escapeString(item) + "\").c_str();");
                addLine("SendMessageA(h_" + comp->name + ", TCM_INSERTITEMA, " + std::to_string(items.size() - 1) + ", (LPARAM)&tci_" + comp->name + "_" + std::to_string(items.size()) + ");");
            }
            addLine("");
            return;
        }

        addLine("// Unknown control: " + comp->name + " (" + comp->type + ")");
    }

    // ==================== generateEventDispatcher ====================
    // 支持两类事件来源：
    //   1) paper 内控件的内嵌 on 事件：button btn { on click { ... } }
    //   2) paper.script 中的事件绑定：Main.script { btn.click { ... } }
    void CodeGenerator::generateEventDispatcher(const Paper *paper, const Script *script)
    {
        bool hasScriptHandlers = script && !script->eventHandlers.empty();
        bool hasInlineEvents = false;
        if (paper)
        {
            for (const auto &c : paper->children)
            {
                if (!c->events.empty())
                {
                    hasInlineEvents = true;
                    break;
                }
            }
        }
        if (!hasScriptHandlers && !hasInlineEvents)
            return;

        struct DispatchItem
        {
            int id;
            std::string eventName;
            const std::vector<std::unique_ptr<Stmt>> *body;
        };
        std::vector<DispatchItem> items;

        if (hasScriptHandlers)
        {
            for (const auto &handler : script->eventHandlers)
            {
                items.push_back({getControlId(handler->componentName), handler->eventName, &handler->body});
            }
        }
        if (paper)
        {
            for (const auto &c : paper->children)
            {
                for (const auto &kv : c->events)
                {
                    items.push_back({getControlId(c->name), kv.first, &kv.second});
                }
            }
        }

        // 按 control id 分组
        std::map<int, std::vector<std::pair<std::string, const std::vector<std::unique_ptr<Stmt>> *>>> eventMap;
        for (const auto &it : items)
        {
            eventMap[it.id].push_back({it.eventName, it.body});
        }

        indentLevel++;
        addLine("switch (LOWORD(wParam)) {");
        for (const auto &[id, events] : eventMap)
        {
            addLine("    case " + std::to_string(id) + ": {");
            indentLevel++;
            for (const auto &[eventName, body] : events)
            {
                std::string notifyCheck;
                if (eventName == "click")
                {
                    notifyCheck = "HIWORD(wParam) == BN_CLICKED";
                }
                else if (eventName == "dblclick")
                {
                    notifyCheck = "HIWORD(wParam) == BN_DOUBLECLICKED";
                }
                else if (eventName == "change")
                {
                    notifyCheck = "HIWORD(wParam) == EN_CHANGE || HIWORD(wParam) == CBN_SELCHANGE";
                }
                else if (eventName == "select")
                {
                    notifyCheck = "HIWORD(wParam) == LBN_SELCHANGE || HIWORD(wParam) == CBN_SELCHANGE";
                }
                else if (eventName == "scroll")
                {
                    notifyCheck = "HIWORD(wParam) == TB_THUMBTRACK || HIWORD(wParam) == TB_ENDTRACK";
                }
                else
                {
                    notifyCheck = "true";
                }

                addLine("if (" + notifyCheck + ") {");
                indentLevel++;
                _scope.clear(); // 每个 event handler 独立作用域
                // 声明控件变量（Value 包装 HWND）
                if (paper)
                {
                    for (const auto &c : paper->children)
                    {
                        if (c->type != "menu" && c->type != "timer")
                        {
                            _scope[c->name] = c->type;
                            addLine("Value " + c->name + " = Value::makeHandle((void*)h_" + c->name + ");");
                        }
                    }
                }
                for (const auto &stmt : *body)
                    generateStmt(stmt.get());
                indentLevel--;
                addLine("}");
            }
            indentLevel--;
            addLine("        break;");
            addLine("    }");
        }
        addLine("    default: break;");
        indentLevel--;
        addLine("}");
        addLine("break;");
    }

    // ==================== generatePaper ====================
    void CodeGenerator::generatePaper(const Paper *paper, const Script *script)
    {
        if (!paper)
            return;

        std::string title = "Paper6 Application";
        int width = 800, height = 600;
        for (const auto &p : paper->props)
        {
            if (!p.value)
                continue;
            if (auto *lit = dynamic_cast<LiteralExpr *>(p.value.get()))
            {
                Value val = lit->value;
                if (p.name == "title")
                    title = val.asString();
                else if (p.name == "width")
                    width = val.asInt();
                else if (p.name == "height")
                    height = val.asInt();
            }
        }

        addLine("HWND hMainWnd;");
        for (const auto &child : paper->children)
        {
            if (child->type != "menu" && child->type != "timer")
            {
                addLine("HWND h_" + child->name + ";");
            }
        }
        addLine("");

        addLine("void CreateControls(HWND hWnd) {");
        indentLevel++;
        addLine("hMainWnd = hWnd;");
        for (const auto &child : paper->children)
        {
            generateComponent(child.get());
        }
        indentLevel--;
        addLine("}");
        addLine("");

        bool hasColors = hasCustomColors(paper);

        addLine("LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {");
        indentLevel++;
        if (hasColors)
        {
            addLine("    static std::map<int, HBRUSH> brushCache;");
        }
        addLine("    switch (msg) {");
        addLine("        case WM_CREATE:");
        addLine("            CreateControls(hWnd);");
        addLine("            return 0;");
        addLine("        case WM_COMMAND:");
        if (script || (paper && !paper->children.empty()))
        {
            // 检查是否真的有事件处理器
            bool hasAnyHandler = false;
            if (script && !script->eventHandlers.empty())
                hasAnyHandler = true;
            if (paper)
            {
                for (const auto &c : paper->children)
                {
                    if (!c->events.empty())
                    {
                        hasAnyHandler = true;
                        break;
                    }
                }
            }
            if (hasAnyHandler)
            {
                generateEventDispatcher(paper, script);
            }
            else
            {
                addLine("            break;");
            }
        }
        else
        {
            addLine("            break;");
        }
        if (hasColors)
        {
            addLine("        case WM_CTLCOLORSTATIC: {");
            addLine("            HDC hdc = (HDC)wParam;");
            addLine("            HWND hCtrl = (HWND)lParam;");
            addLine("            int id = GetDlgCtrlID(hCtrl);");
            addLine("            COLORREF textColor = RGB(0, 0, 0);");
            addLine("            COLORREF bgColor = RGB(255, 255, 255);");
            addLine("            HBRUSH hBrush = NULL;");
            addLine("            switch (id) {");
            for (const auto &child : paper->children)
            {
                std::string color = "";
                std::string bgColor = "";
                for (const auto &p : child->props)
                {
                    if (!p.value)
                        continue;
                    if (auto *lit = dynamic_cast<LiteralExpr *>(p.value.get()))
                    {
                        Value val = lit->value;
                        if (p.name == "color")
                        {
                            if (val.isString())
                                color = val.asString();
                            else if (val.isColor())
                                color = val.asColor();
                        }
                        if (p.name == "background")
                        {
                            if (val.isString())
                                bgColor = val.asString();
                            else if (val.isColor())
                                bgColor = val.asColor();
                        }
                    }
                }
                if (!color.empty() || !bgColor.empty())
                {
                    int id = getControlId(child->name);
                    addLine("                case " + std::to_string(id) + ": {");
                    if (!color.empty())
                    {
                        addLine("                    textColor = " + colorToRGB(color) + ";");
                    }
                    if (!bgColor.empty())
                    {
                        addLine("                    bgColor = " + colorToRGB(bgColor) + ";");
                    }
                    addLine("                    auto it = brushCache.find(id);");
                    addLine("                    if (it != brushCache.end()) {");
                    addLine("                        hBrush = it->second;");
                    addLine("                    } else {");
                    addLine("                        hBrush = CreateSolidBrush(bgColor);");
                    addLine("                        brushCache[id] = hBrush;");
                    addLine("                    }");
                    addLine("                    break;");
                    addLine("                }");
                }
            }
            addLine("                default:");
            addLine("                    break;");
            addLine("            }");
            addLine("            SetTextColor(hdc, textColor);");
            addLine("            SetBkColor(hdc, bgColor);");
            addLine("            if (hBrush) {");
            addLine("                return (LRESULT)hBrush;");
            addLine("            }");
            addLine("            return (LRESULT)GetStockObject(WHITE_BRUSH);");
            addLine("        }");
        }
        addLine("        case WM_DESTROY: {");
        if (hasColors)
        {
            addLine("            for (auto& pair : brushCache) {");
            addLine("                DeleteObject(pair.second);");
            addLine("            }");
            addLine("            brushCache.clear();");
        }
        addLine("            PostQuitMessage(0);");
        addLine("            return 0;");
        addLine("        }");
        addLine("    }");
        addLine("    return DefWindowProcA(hWnd, msg, wParam, lParam);");
        indentLevel--;
        addLine("}");
        addLine("");

        addLine("int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,");
        addLine("    LPSTR lpCmdLine, int nCmdShow) {");
        indentLevel++;
        addLine("hInst = hInstance;");
        addLine("");

        addLine("// Enable visual styles");
        addLine("INITCOMMONCONTROLSEX icex;");
        addLine("icex.dwSize = sizeof(INITCOMMONCONTROLSEX);");
        addLine("icex.dwICC = ICC_WIN95_CLASSES | ICC_BAR_CLASSES | ICC_PROGRESS_CLASS | ICC_UPDOWN_CLASS | ICC_TAB_CLASSES;");
        addLine("InitCommonControlsEx(&icex);");
        addLine("");

        addLine("WNDCLASSEXA wc = { sizeof(WNDCLASSEXA) };");
        addLine("wc.lpfnWndProc = WndProc;");
        addLine("wc.hInstance = hInstance;");
        addLine("wc.hCursor = LoadCursorA(NULL, IDC_ARROW);");
        addLine("wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);");
        addLine("wc.lpszClassName = \"" + paper->name + "Class\";");
        addLine("RegisterClassExA(&wc);");
        addLine("");

        addLine("HWND hWnd = CreateWindowExA(0, \"" + paper->name + "Class\", utf8_to_acp(\"" + escapeString(title) + "\").c_str(),");
        addLine("    WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,");
        addLine("    " + std::to_string(width) + ", " + std::to_string(height) + ",");
        addLine("    NULL, NULL, hInstance, NULL);");
        addLine("");

        addLine("if (!hWnd) return 1;");
        addLine("");

        addLine("// Apply font to main window and all child controls");
        addLine("HFONT hMainFont = CreateFontA(");
        addLine("    -20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,");
        addLine("    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,");
        addLine("    DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, \"LXGW WenKai Mono Medium\");");
        addLine("if (hMainFont) {");
        indentLevel++;
        addLine("    SendMessageA(hWnd, WM_SETFONT, (WPARAM)hMainFont, TRUE);");
        addLine("    EnumChildWindows(hWnd, [](HWND hChild, LPARAM lParam) -> BOOL {");
        indentLevel++;
        addLine("        SendMessageA(hChild, WM_SETFONT, (WPARAM)lParam, TRUE);");
        addLine("        return TRUE;");
        indentLevel--;
        addLine("    }, (LPARAM)hMainFont);");
        indentLevel--;
        addLine("}");
        addLine("");

        addLine("ShowWindow(hWnd, nCmdShow);");
        addLine("UpdateWindow(hWnd);");
        addLine("");

        addLine("MSG msg;");
        addLine("while (GetMessageA(&msg, NULL, 0, 0)) {");
        addLine("    TranslateMessage(&msg);");
        addLine("    DispatchMessageA(&msg);");
        addLine("}");
        addLine("return (int)msg.wParam;");
        indentLevel--;
        addLine("}");
    }

    void CodeGenerator::generateScript(const Script *script)
    {
        if (!script)
            return;
        for (const auto &func : script->functions)
        {
            // 返回类型映射：把脚本类型（value/bool/int/double/string/void/自定义/空）→ C++
            auto mapType = [](const std::string &t) -> std::string
            {
                if (t.empty() || t == "value")
                    return "Value";
                if (t == "void")
                    return "void";
                if (t == "bool")
                    return "bool";
                if (t == "int")
                    return "long long";
                if (t == "double")
                    return "double";
                if (t == "string")
                    return "std::string";
                // 自定义类型（Student 等）：参数/返回一律用 Value（句柄）
                return "Value";
            };
            std::string retType = mapType(func->returnType);
            std::string sig = retType + " " + func->name + "(";
            for (size_t i = 0; i < func->params.size(); i++)
            {
                const auto &p = func->params[i];
                if (i > 0)
                    sig += ", ";
                sig += mapType(p.second) + " " + p.first;
            }
            sig += ") {";
            addLine(sig);
            indentLevel++;
            _scope.clear(); // 每个 script 函数独立作用域
            // 参数入作用域（类型用映射后的）
            for (size_t i = 0; i < func->params.size(); i++)
            {
                const auto &p = func->params[i];
                std::string t = func->params[i].second.empty() ? "value" : func->params[i].second;
                _scope[p.first] = t;
            }
            for (const auto &stmt : func->body)
            {
                generateStmt(stmt.get());
            }
            indentLevel--;
            addLine("}");
            addLine("");
        }
    }

    // ==================== generateClassMethodBody ====================
    void CodeGenerator::generateClassMethodBody(
        const std::string &className,
        const ClassInfo &info,
        const ClassMethodInfo &m,
        const std::vector<std::unique_ptr<Stmt>> &body)
    {
        // 参数名集合（避免别名冲突）
        std::set<std::string> paramNames;
        for (const auto &p : m.params)
            paramNames.insert(p.second);

        // 字段的 auto& 别名：非参数名的字段用此简化裸字段访问
        for (const auto &f : info.fields)
        {
            if (paramNames.count(f))
                continue;
            output << "auto& " << f << " = _this[\"" << f << "\"];\n";
        }
        // 构造函数额外加：参数名如果和字段名相同，也赋值 _this[name] = name;
        if (m.isConstructor)
        {
            for (const auto &p : m.params)
            {
                if (info.fields.count(p.second))
                {
                    output << "_this[\"" << p.second << "\"] = " << p.second << ";\n";
                }
            }
        }

        // 正式 body：按 indentLevel 规范输出
        for (const auto &stmt : body)
            generateStmt(stmt.get());
    }

    // ==================== generateAllClasses ====================
    void CodeGenerator::generateAllClasses(const AST &ast)
    {
        // 1. 填 _classInfo
        _classInfo.clear();
        for (const auto &c : ast.classes)
        {
            ClassInfo ci;
            for (const auto &f : c->fields)
                ci.fields.insert(f.name);
            for (const auto &m : c->methods)
            {
                ClassMethodInfo mi;
                mi.returnType = m->returnType;
                mi.isConstructor = m->isConstructor;
                for (const auto &p : m->params)
                {
                    mi.params.emplace_back(p.first, p.second);
                }
                ci.methods[m->name] = mi;
            }
            _classInfo[c->name] = ci;
        }

        // 2. 生成类的方法函数（写入 imports）
        imports << "// ===== Class helpers generated =====\n";
        for (const auto &c : ast.classes)
        {
            const auto &info = _classInfo[c->name];

            for (const auto &m : c->methods)
            {
                const ClassMethodInfo &mi = info.methods.at(m->name);
                // Paper6 动态类型：所有非 void 方法都返回 Value
                bool isVoid = (m->returnType.empty() || m->returnType == "void");
                std::string retType = isVoid ? "void" : "Value";
                imports << retType << " " << c->name << "__" << m->name << "(Value _this";
                for (const auto &p : m->params)
                {
                    if (p.first == "int")
                        imports << ", int " << p.second;
                    else if (p.first == "double")
                        imports << ", double " << p.second;
                    else if (p.first == "string" || p.first == "String")
                        imports << ", std::string " << p.second;
                    else if (p.first == "bool")
                        imports << ", bool " << p.second;
                    else
                        imports << ", Value " << p.second;
                }
                imports << ") {\n";
                // 先把方法体写到 output（此时 output 是空的），然后搬运到 imports
                output.str("");
                {
                    generateClassMethodBody(c->name, info, mi, m->body);
                }
                imports << output.str();
                output.str("");
                imports << "}\n\n";
            }
        }
    }

    void CodeGenerator::generate(const AST &ast, const std::string &cppFile,
                                 const std::string &hppFile, bool debug, bool injectPslib)
    {
        debugMode = debug;
        output.str("");
        imports.str("");
        controlIds.clear();
        radioGroups.clear();
        _classInfo.clear();
        _scope.clear();
        indentLevel = 0;

        // 绑定 classInfo / scope 指针给父类
        this->classInfo = &_classInfo;
        this->scope = &_scope;

        // 构建顶层函数名集合，用于 therebe(function, name) 检查
        std::set<std::string> topLevelFuncSet;
        if (ast.script)
        {
            for (const auto &func : ast.script->functions)
                topLevelFuncSet.insert(func->name);
        }
        if (ast.paper && ast.paper->script)
        {
            for (const auto &func : ast.paper->script->functions)
                topLevelFuncSet.insert(func->name);
        }
        _topLevelFuncs = topLevelFuncSet;
        this->topLevelFuncs = &_topLevelFuncs;

        // 绑定 usingDirectives 指针给父类
        this->usingDirectives = &ast.usingDirectives;

        // debug 模式：注入调试宏到生成的 C++ 代码
        if (debug)
        {
            imports << "// ===== DEBUG SUPPORT =====\n";
            imports << "#define DBG_LOG(msg) std::printf(\"[DBG] %%s: %%s\\n\", __FILE__, msg)\n";
            imports << "#define DBG_VAR(x) DBG_LOG(#x \" = \" + toString(x))\n";
            imports << "#define DBG_BREAK() std::printf(\"[DBG] breakpoint at %%s:%d\\n\", __LINE__) /* set breakpoint here */\n";
            imports << "\n";
        }

        std::set<std::string> usedFunctions;
        // 递归收集某个Component及其所有子组件的 events 内的函数调用
        std::function<void(const Component *)> collectCompCalls = [&](const Component *comp)
        {
            if (!comp)
                return;
            for (const auto &[evName, body] : comp->events)
            {
                for (const auto &stmt : body)
                {
                    collectCalls(stmt.get(), usedFunctions);
                }
            }
            for (const auto &child : comp->children)
            {
                collectCompCalls(child.get());
            }
        };
        // 顶层 ast.script 存的是顶层函数定义（typename T; T maxT(T a,T b){}）
        if (ast.script)
        {
            for (const auto &func : ast.script->functions)
            {
                for (const auto &stmt : func->body)
                {
                    collectCalls(stmt.get(), usedFunctions);
                }
            }
            for (const auto &handler : ast.script->eventHandlers)
            {
                for (const auto &stmt : handler->body)
                {
                    collectCalls(stmt.get(), usedFunctions);
                }
            }
        }
        // paper.script 存的是某个窗口的事件处理器（xxx.script { btn.click {} }）
        if (ast.paper && ast.paper->script)
        {
            for (const auto &func : ast.paper->script->functions)
            {
                for (const auto &stmt : func->body)
                {
                    collectCalls(stmt.get(), usedFunctions);
                }
            }
            for (const auto &handler : ast.paper->script->eventHandlers)
            {
                for (const auto &stmt : handler->body)
                {
                    collectCalls(stmt.get(), usedFunctions);
                }
            }
        }
        // Paper 下的所有组件（button/textarea/entry...）中的内联 on click { ... } 事件
        if (ast.paper)
        {
            for (const auto &child : ast.paper->children)
            {
                collectCompCalls(child.get());
            }
        }

        // 收集控件类型
        std::set<std::string> controlTypes;
        if (ast.paper)
            collectControlTypes(ast.paper.get(), controlTypes);

        // ===== 动态 include 生成 =====
        std::vector<std::string> neededIncludes;
        collectNeededIncludes(usedFunctions, controlTypes, neededIncludes);

        imports << "// import.hpp - Generated by Paper6\n";
        imports << "#pragma once\n";
        for (const auto &inc : neededIncludes)
            imports << inc << "\n";
        imports << "\n";
        imports << "using namespace std;\n\n";

        generateValueDefinition();

        // ===== UTF 转换辅助函数 =====
        // utf8_to_acp 始终需要（控件文本/窗口标题使用）
        imports << "// UTF-8 -> ANSI (ACP)\n";
        imports << "inline std::string utf8_to_acp(const std::string& u8) {\n";
        imports << "    if (u8.empty()) return std::string();\n";
        imports << "    int wlen = MultiByteToWideChar(CP_UTF8, 0, u8.c_str(), (int)u8.size(), NULL, 0);\n";
        imports << "    std::wstring w(wlen, 0);\n";
        imports << "    MultiByteToWideChar(CP_UTF8, 0, u8.c_str(), (int)u8.size(), &w[0], wlen);\n";
        imports << "    int alen = WideCharToMultiByte(CP_ACP, 0, w.c_str(), (int)w.size(), NULL, 0, NULL, NULL);\n";
        imports << "    std::string ret(alen, 0);\n";
        imports << "    WideCharToMultiByte(CP_ACP, 0, w.c_str(), (int)w.size(), &ret[0], alen, NULL, NULL);\n";
        imports << "    return ret;\n";
        imports << "}\n";
        // utf8_to_wide 按需注入（仅 MessageBoxW 等宽字符 API 需要）
        if (needsUtf8Conv(usedFunctions))
        {
            imports << "// UTF-8 -> wide\n";
            imports << "inline std::wstring utf8_to_wide(const std::string& u8) {\n";
            imports << "    if (u8.empty()) return std::wstring();\n";
            imports << "    int len = MultiByteToWideChar(CP_UTF8, 0, u8.c_str(), (int)u8.size(), NULL, 0);\n";
            imports << "    std::wstring ret(len, 0);\n";
            imports << "    MultiByteToWideChar(CP_UTF8, 0, u8.c_str(), (int)u8.size(), &ret[0], len);\n";
            imports << "    return ret;\n";
            imports << "}\n";
        }
        imports << "\n";

        // ===== ostream operator<< 按需注入 =====
        if (usedFunctions.count("print"))
        {
            imports << "inline std::ostream& operator<<(std::ostream& os, const Value& v) { return os << v.toString(); }\n\n";
        }

        if (injectPslib)
        {
            // ===== 排除用户自定义的函数（避免与 pslib 冲突）=====
            std::set<std::string> userDefinedFuncs;
            if (ast.script)
            {
                for (const auto &func : ast.script->functions)
                {
                    userDefinedFuncs.insert(func->name);
                }
            }
            if (ast.paper && ast.paper->script)
            {
                for (const auto &func : ast.paper->script->functions)
                {
                    userDefinedFuncs.insert(func->name);
                }
            }
            // 从 usedFunctions 中移除用户自定义的函数
            for (const auto &name : userDefinedFuncs)
            {
                usedFunctions.erase(name);
            }

            // ===== usedFunctions 传递闭包：若A调用B，B也必须注入 =====
            // 做法：对已选函数，在其 body 文本中搜索所有在 table 中存在的函数名
            bool changed = true;
            while (changed)
            {
                changed = false;
                std::set<std::string> toAdd;
                for (const auto &name : usedFunctions)
                {
                    auto entries = table.getAll(name);
                    for (const auto *entry : entries)
                    {
                        if (!entry)
                            continue;
                        // 检查 entry->body 是否包含任何其它存在于 table 的 pslib 函数调用
                        // 用粗粒度正则: \bFUNCNAME\s*\(  即 "名字(" 形式
                        const std::string &body = entry->body;
                        // 遍历 table 中所有函数名
                        // 注: 这里用 exists() 检查
                        table.forEachName([&](const std::string &otherName)
                                          {
                            if (usedFunctions.count(otherName) || toAdd.count(otherName)) return;
                            if (name == otherName) return; // 自引用不用加
                            // 在 body 中找 "otherName("
                            size_t pos = 0;
                            while ((pos = body.find(otherName, pos)) != std::string::npos) {
                                // name 前后必须是标识符边界
                                bool leftOK = (pos == 0);
                                if (!leftOK) {
                                    char c = body[pos - 1];
                                    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                                          (c >= '0' && c <= '9') || c == '_'))
                                        leftOK = true;
                                }
                                size_t endpos = pos + otherName.size();
                                bool rightOK = false;
                                // 允许的右边字符: ' ' '\t' '(' '\n' '\r'
                                if (endpos < body.size()) {
                                    char c = body[endpos];
                                    if (c == '(' || c == ' ' || c == '\t' || c == '\n' || c == '\r')
                                        rightOK = true;
                                }
                                if (leftOK && rightOK) {
                                    // 再验证后边一定位置内有 '(' （函数调用）
                                    size_t k = endpos;
                                    bool foundLP = false;
                                    while (k < body.size() && k < endpos + 64) {
                                        if (body[k] == '(') { foundLP = true; break; }
                                        if (body[k] != ' ' && body[k] != '\t' && body[k] != '\n' && body[k] != '\r') break;
                                        k++;
                                    }
                                    if (foundLP) {
                                        toAdd.insert(otherName);
                                        break;
                                    }
                                }
                                pos = endpos;
                            } });
                    }
                }
                if (!toAdd.empty())
                {
                    for (const auto &n : toAdd)
                    {
                        usedFunctions.insert(n);
                    }
                    changed = true;
                }
            }

            // ===== 第一步：生成所有待注入函数的前置声明，避免相互/反向引用失败 =====
            for (const auto &name : usedFunctions)
            {
                auto entries = table.getAll(name);
                for (const auto *entry : entries)
                {
                    if (!entry)
                        continue;
                    std::string returnType = (entry->returnType == "value") ? "Value" : entry->returnType;
                    std::string decl = returnType + " " + entry->name + "(";
                    for (size_t i = 0; i < entry->paramNames.size(); i++)
                    {
                        if (i > 0)
                            decl += ", ";
                        std::string paramType = (entry->paramTypes[i] == "value") ? "Value" : entry->paramTypes[i];
                        decl += paramType + " " + entry->paramNames[i];
                    }
                    decl += ");\n";
                    imports << decl;
                }
            }
            imports << "\n// ===== pslib function implementations =====\n";

            // ===== 第二步：实现体 =====
            for (const auto &name : usedFunctions)
            {
                auto entries = table.getAll(name);
                for (const auto *entry : entries)
                {
                    if (entry)
                    {
                        imports << generateFunctionCode(*entry);
                    }
                }
            }
        }

        // Class 辅助函数生成到 imports
        generateAllClasses(ast);

        addLine("// main.cpp - Generated by Paper6");
        addLine("#include \"import.hpp\"");
        addLine("");
        addLine("HINSTANCE hInst;");
        addLine("");

        // Script 函数（maxT / minT 等顶层函数）必须放在 import.hpp 里，这样事件处理器、IIFE 里才能看到声明。
        // 做法：先把 main.cpp 已写的内容暂存，清空 output 后 generateScript 生成函数定义，最后把它移到 imports。
        if (ast.script)
        {
            std::string savedMain = output.str();
            output.str("");
            generateScript(ast.script.get());
            std::string scriptContent = output.str();
            output.str(savedMain);
            output.seekp(0, std::ios_base::end); // ostringstream::str(s) 默认 put pointer 回到开头，必须 seek 到末尾追加
            imports << scriptContent;
        }

        if (ast.paper)
        {
            const Script *paperScript = (ast.paper->script) ? ast.paper->script.get() : ast.script.get();
            generatePaper(ast.paper.get(), paperScript);
        }

        if (!ast.paper)
        {
            addLine("int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,");
            addLine("    LPSTR lpCmdLine, int nCmdShow) { return 0; }");
        }
    }

    // ===== 扫描控件类型 =====
    void CodeGenerator::collectControlTypes(const Paper *paper, std::set<std::string> &types)
    {
        if (!paper)
            return;
        for (const auto &child : paper->children)
        {
            types.insert(child->type);
            // 递归扫描 group/panel/canvas 等容器子控件
            if (child->type == "group" || child->type == "panel" || child->type == "canvas")
            {
                for (const auto &sub : child->children)
                {
                    types.insert(sub->type);
                }
            }
        }
    }

    // ===== 计算所需 include 列表 =====
    void CodeGenerator::collectNeededIncludes(const std::set<std::string> &usedFunctions,
                                              const std::set<std::string> &controlTypes,
                                              std::vector<std::string> &includes)
    {
        auto addInc = [&](const std::string &inc)
        {
            for (const auto &e : includes)
                if (e == inc)
                    return;
            includes.push_back(inc);
        };

        // 始终需要的
        addInc("#include <windows.h>");
        addInc("#include <string>");
        addInc("#include <vector>");
        addInc("#include <map>");
        addInc("#include <sstream>");
        addInc("#include <memory>"); // defer 使用 shared_ptr

        // 始终需要 commctrl.h (InitCommonControlsEx)
        addInc("#include <commctrl.h>");

        // 需要 iostream 的函数
        if (usedFunctions.count("print"))
        {
            addInc("#include <iostream>");
        }

        // 需要 fstream 的函数
        const std::set<std::string> ioFuncs = {"writeFile", "readFile", "appendFile"};
        for (const auto &f : ioFuncs)
            if (usedFunctions.count(f))
            {
                addInc("#include <fstream>");
                break;
            }

        // 需要 cmath 的函数
        const std::set<std::string> mathFuncs = {
            "sin", "cos", "tan", "asin", "acos", "atan",
            "sqrt", "pow", "exp", "log", "log10",
            "abs", "ceil", "floor", "round", "min", "max"};
        for (const auto &f : mathFuncs)
            if (usedFunctions.count(f))
            {
                addInc("#include <cmath>");
                break;
            }

        // 需要 cstdlib 的函数
        const std::set<std::string> cstdlibFuncs = {"rand", "srand", "atoi", "atof", "abs", "exit"};
        for (const auto &f : cstdlibFuncs)
            if (usedFunctions.count(f))
            {
                addInc("#include <cstdlib>");
                break;
            }

        // 需要 ctime 的函数
        const std::set<std::string> ctimeFuncs = {"time", "clock", "gmtime", "localtime", "mktime"};
        for (const auto &f : ctimeFuncs)
            if (usedFunctions.count(f))
            {
                addInc("#include <ctime>");
                break;
            }

        // 需要 filesystem 的函数
        const std::set<std::string> fsFuncs = {
            "createDirectory", "listFiles", "fileExists", "directoryExists",
            "deleteFile", "copyFile", "moveFile", "getPathInfo"};
        for (const auto &f : fsFuncs)
            if (usedFunctions.count(f))
            {
                addInc("#include <filesystem>");
                break;
            }

        // 需要 cstdio 的函数
        const std::set<std::string> cstdioFuncs = {"printf", "sprintf", "fprintf"};
        for (const auto &f : cstdioFuncs)
            if (usedFunctions.count(f))
            {
                addInc("#include <cstdio>");
                break;
            }

        // 需要 algorithm 的函数
        const std::set<std::string> algoFuncs = {
            "sort", "reverse", "find", "count", "max", "min",
            "remove", "unique", "lower_bound", "upper_bound"};
        for (const auto &f : algoFuncs)
            if (usedFunctions.count(f))
            {
                addInc("#include <algorithm>");
                break;
            }
    }

    // ===== 是否需要 UTF 转换辅助函数 =====
    bool CodeGenerator::needsUtf8Conv(const std::set<std::string> &usedFunctions)
    {
        // 使用了宽字符 API 或 ACP 转换的 pslib 函数都需要
        const std::set<std::string> utf8Users = {
            "messageBox", "messageBoxOk", "messageBoxOkCancel",
            "messageBoxYesNo", "messageBoxInfo", "messageBoxWarning",
            "messageBoxError", "messageBoxRetryCancel", "messageBoxAbortRetryIgnore",
            "openFileDialog", "saveFileDialog",
            "shellExecute", "openUrl",
            "clipboardSetText", "clipboardGetText",
            "getUserName", "getComputerName",
            "getModuleFileName", "getCommandLine",
            "findWindow", "outputDebugString",
            "setCurrentDirectory", "getEnvironmentVariable", "setEnvironmentVariable",
            "getLastErrorString", "alert"};
        for (const auto &f : utf8Users)
            if (usedFunctions.count(f))
                return true;
        return false;
    }

    // 递归检查 Paper/Component 树中是否有控件设置了 color/background 属性
    bool CodeGenerator::hasCustomColors(const Paper *paper)
    {
        if (!paper)
            return false;
        auto checkComponent = [](const Component *comp) -> bool
        {
            if (!comp)
                return false;
            for (const auto &p : comp->props)
            {
                if (!p.value)
                    continue;
                if (p.name == "color" || p.name == "background")
                {
                    if (auto *lit = dynamic_cast<LiteralExpr *>(p.value.get()))
                    {
                        std::string v;
                        const Value &val = lit->value;
                        if (val.isString())
                            v = val.asString();
                        else if (val.isColor())
                            v = val.asColor();
                        if (!v.empty())
                            return true;
                    }
                }
            }
            return false;
        };
        for (const auto &child : paper->children)
        {
            if (checkComponent(child.get()))
                return true;
            // 容器类型递归扫描子控件
            if (child->type == "group" || child->type == "panel" || child->type == "canvas")
            {
                for (const auto &sub : child->children)
                {
                    if (checkComponent(sub.get()))
                        return true;
                }
            }
        }
        return false;
    }

} // namespace Paper6