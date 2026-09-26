// include/codegen/codegen_core.cpp
// Paper6 — 代码生成核心实现

#include "codegen_core.hpp"

namespace Paper6
{

    CodeGeneratorCore::CodeGeneratorCore(std::stringstream &out, std::stringstream &imp, int &indent)
        : output(out), imports(imp), indentLevel(indent) {}

    // ===== 解析类型别名，递归展开 =====
    std::string CodeGeneratorCore::resolveType(const std::string &typeName,
        const std::map<std::string, std::string> &usingDirectives) const
    {
        auto it = usingDirectives.find(typeName);
        if (it != usingDirectives.end() && it->second != typeName)
            return resolveType(it->second, usingDirectives);
        return typeName;
    }

    // ===== 将 Paper6 变量声明类型转换为 C++ 类型 =====
    std::string CodeGeneratorCore::generateVarDeclType(const std::string &paperType,
        const std::map<std::string, std::string> &usingDirectives) const
    {
        std::string resolved = resolveType(paperType, usingDirectives);
        if (resolved == "int")      return "int";
        if (resolved == "double")   return "double";
        if (resolved == "string")   return "std::string";
        if (resolved == "bool")     return "bool";
        if (resolved == "value")    return "Value";
        // 自定义类或泛型参数：仍是 Value
        return "Value";
    }

    void CodeGeneratorCore::addLine(const std::string &line)
    {
        for (int i = 0; i < indentLevel; i++)
            output << "    ";
        output << line << "\n";
    }

    // ============================================================
    //  表达式生成分派
    // ============================================================
    void CodeGeneratorCore::generateExpr(const Expr *expr)
    {
        if (!expr) return;
        if (auto *lit = dynamic_cast<const LiteralExpr *>(expr))        { genLiteral(lit);     return; }
        if (auto *ident = dynamic_cast<const IdentifierExpr *>(expr))   { genIdentifier(ident); return; }
        if (auto *bin = dynamic_cast<const BinaryExpr *>(expr))         { genBinary(bin);      return; }
        if (auto *unary = dynamic_cast<const UnaryExpr *>(expr))        { genUnary(unary);     return; }
        if (auto *call = dynamic_cast<const CallExpr *>(expr))          { genCall(call);       return; }
        if (auto *array = dynamic_cast<const ArrayExpr *>(expr))        { genArray(array);     return; }
        if (auto *idx = dynamic_cast<const IndexExpr *>(expr))          { genIndex(idx);       return; }
        if (auto *ctor = dynamic_cast<const ObjectCtorExpr *>(expr))    { genObjectCtor(ctor); return; }
        if (auto *rng = dynamic_cast<const RangeExpr *>(expr))          { genRange(rng);       return; }
        if (auto *te = dynamic_cast<const TernaryExpr *>(expr))         { genTernary(te);      return; }
        if (auto *isx = dynamic_cast<const IsExpr *>(expr))             { genIs(isx);          return; }
        if (auto *tb = dynamic_cast<const TherebeExpr *>(expr))         { genTherebe(tb);      return; }
        if (auto *hv = dynamic_cast<const HaveExpr *>(expr))            { genHave(hv);         return; }
        if (auto *lc = dynamic_cast<const ListComprehensionExpr *>(expr)){ genListComp(lc);    return; }
        output << "/* unknown expr */";
    }

    // ============================================================
    //  语句生成分派
    // ============================================================
    void CodeGeneratorCore::generateStmt(const Stmt *stmt)
    {
        if (!stmt) return;
        if (auto *varDecl = dynamic_cast<const VarDeclStmt *>(stmt))  { genVarDecl(varDecl);  return; }
        if (auto *expr = dynamic_cast<const ExprStmt *>(stmt))        { genExprStmt(expr);    return; }
        if (auto *ifStmt = dynamic_cast<const IfStmt *>(stmt))        { genIf(ifStmt);        return; }
        if (auto *ret = dynamic_cast<const ReturnStmt *>(stmt))       { genReturn(ret);       return; }
        if (auto *block = dynamic_cast<const BlockStmt *>(stmt))      { genBlock(block);      return; }
        if (auto *forStmt = dynamic_cast<const ForStmt *>(stmt))      { genFor(forStmt);      return; }
        if (auto *whileStmt = dynamic_cast<const WhileStmt *>(stmt))  { genWhile(whileStmt);  return; }
        if (auto *throwStmt = dynamic_cast<const ThrowStmt *>(stmt))  { genThrow(throwStmt);  return; }
        if (auto *tryStmt = dynamic_cast<const TryStmt *>(stmt))      { genTry(tryStmt);      return; }
        if (auto *defer = dynamic_cast<const DeferStmt *>(stmt))      { genDefer(defer);      return; }
        if (auto *expect = dynamic_cast<const ExpectStmt *>(stmt))    { genExpect(expect);    return; }
        if (auto *when = dynamic_cast<const WhenStmt *>(stmt))        { genWhen(when);        return; }
        addLine("/* unknown stmt */");
    }

    // ============================================================
    //  表达式生成：genXxx
    // ============================================================

    void CodeGeneratorCore::genLiteral(const LiteralExpr *lit)
    {
        const Value &v = lit->value;
        if (v.isInt())
            output << v.asInt();
        else if (v.isFloat())
            output << v.asFloat();
        else if (v.isString())
            output << "std::string(\"" << escapeString(v.asString()) << "\")";
        else if (v.isBool())
            output << (v.asBool() ? "true" : "false");
        else if (v.isColor())
            output << "std::string(\"" << v.asColor() << "\")";
        else
            output << "nullptr";
    }

    void CodeGeneratorCore::genIdentifier(const IdentifierExpr *ident)
    {
        output << ident->name;
    }

    void CodeGeneratorCore::genBinary(const BinaryExpr *bin)
    {
        // ===== 成员访问 s.name => s["name"] =====
        if (bin->op == ".")
        {
            // 特殊处理: .all 批量操作
            if (auto *id = dynamic_cast<const IdentifierExpr *>(bin->right.get()))
            {
                if (id->name == "all")
                {
                    if (!m_allReplaceTarget.empty())
                    {
                        std::string leftName;
                        if (auto *leftId = dynamic_cast<const IdentifierExpr *>(bin->left.get()))
                            leftName = leftId->name;
                        if (leftName == m_allReplaceTarget)
                        {
                            output << "_e";
                            return;
                        }
                    }
                    generateExpr(bin->left.get());
                    return;
                }
            }
            generateExpr(bin->left.get());
            output << "[\"";
            if (auto *id = dynamic_cast<const IdentifierExpr *>(bin->right.get()))
                output << id->name;
            output << "\"]";
            return;
        }

        // ===== .all 批量赋值: arr.all = expr =====
        if (bin->op == "=")
        {
            if (auto *leftBin = dynamic_cast<const BinaryExpr *>(bin->left.get()))
            {
                if (leftBin->op == ".")
                {
                    if (auto *id = dynamic_cast<const IdentifierExpr *>(leftBin->right.get()))
                    {
                        if (id->name == "all")
                        {
                            std::string containerName;
                            if (auto *leftId = dynamic_cast<const IdentifierExpr *>(leftBin->left.get()))
                                containerName = leftId->name;
                            output << "([&]() { auto& _arr = ";
                            generateExpr(leftBin->left.get());
                            output << "; for (auto& _e : _arr.arrayVal) { _e = ";
                            std::string savedTarget = m_allReplaceTarget;
                            m_allReplaceTarget = containerName;
                            generateExpr(bin->right.get());
                            m_allReplaceTarget = savedTarget;
                            output << "; } })()";
                            return;
                        }
                    }
                }
            }
        }

        output << "(";
        generateExpr(bin->left.get());
        output << " " << bin->op << " ";
        generateExpr(bin->right.get());
        output << ")";
    }

    void CodeGeneratorCore::genUnary(const UnaryExpr *unary)
    {
        if (unary->op == "-")
        {
            output << "(-";
            generateExpr(unary->operand.get());
            output << ")";
        }
        else if (unary->op == "!")
        {
            output << "!(";
            generateExpr(unary->operand.get());
            output << ")";
        }
    }

    void CodeGeneratorCore::genCall(const CallExpr *call)
    {
        // ===== 成员方法调用: target.method(args) =====
        if (call->target)
        {
            // ===== .all.method() 批量调用 =====
            auto *binTgt = dynamic_cast<const BinaryExpr *>(call->target.get());
            if (binTgt && binTgt->op == ".")
            {
                auto *rightId = dynamic_cast<const IdentifierExpr *>(binTgt->right.get());
                auto *leftBin = dynamic_cast<const BinaryExpr *>(binTgt->left.get());
                if (rightId && leftBin && leftBin->op == ".")
                {
                    auto *allId = dynamic_cast<const IdentifierExpr *>(leftBin->right.get());
                    if (allId && allId->name == "all")
                    {
                        output << "([&]() { auto& _arr = ";
                        generateExpr(leftBin->left.get());
                        output << "; for (auto& _e : _arr.arrayVal) { _e[\"";
                        output << rightId->name;
                        output << "\"](";
                        for (size_t i = 0; i < call->args.size(); i++)
                        {
                            if (i > 0) output << ", ";
                            generateExpr(call->args[i].get());
                        }
                        output << "); } })()";
                        return;
                    }
                }
            }

            // target 必须是 BinaryExpr(op="."): self_expr + method_name
            std::string methodName;
            if (binTgt && binTgt->op == ".")
            {
                if (auto *id = dynamic_cast<const IdentifierExpr *>(binTgt->right.get()))
                    methodName = id->name;
            }

            // 查 self 的类型: self_expr 是 Identifier 就走 scope
            std::string selfClassName;
            std::string selfExprStr;
            if (auto *selfId = dynamic_cast<const IdentifierExpr *>(
                    binTgt ? binTgt->left.get() : nullptr))
            {
                if (scope)
                {
                    auto it = scope->find(selfId->name);
                    if (it != scope->end())
                        selfClassName = it->second;
                }
                selfExprStr = selfId->name;
            }

            // 根据 selfClassName 和 methodName 生成 Class__method(self, args)
            if (!selfClassName.empty() && classInfo)
            {
                auto ci = classInfo->find(selfClassName);
                if (ci != classInfo->end() && ci->second.methods.count(methodName))
                {
                    output << selfClassName << "__" << methodName << "(" << selfExprStr;
                    for (size_t i = 0; i < call->args.size(); i++)
                    {
                        output << ", ";
                        generateExpr(call->args[i].get());
                    }
                    output << ")";
                    return;
                }
            }
            // fallback: 生成 function-like call 占位
            output << "/* class call " << selfClassName << "." << methodName << " */ Value()";
            return;
        }

        // ===== alert: 直接调用 MessageBoxW (UTF-8 安全) =====
        if (call->callee == "alert")
        {
            output << "MessageBoxW(NULL, utf8_to_wide(Value(";
            if (!call->args.empty())
                generateExpr(call->args[0].get());
            output << ").toString()).c_str(), L\"Paper6\", MB_OK)";
            return;
        }
        // ===== print: 直接调用 std::cout =====
        if (call->callee == "print")
        {
            output << "std::cout << Value(";
            if (!call->args.empty())
                generateExpr(call->args[0].get());
            output << ").toString() << std::endl";
            return;
        }
        // ===== 普通函数调用 =====
        output << call->callee << "(";
        for (size_t i = 0; i < call->args.size(); i++)
        {
            if (i > 0) output << ", ";
            generateExpr(call->args[i].get());
        }
        output << ")";
    }

    void CodeGeneratorCore::genArray(const ArrayExpr *array)
    {
        output << "std::vector<Value>{";
        for (size_t i = 0; i < array->elements.size(); i++)
        {
            if (i > 0) output << ", ";
            generateExpr(array->elements[i].get());
        }
        output << "}";
    }

    void CodeGeneratorCore::genIndex(const IndexExpr *idx)
    {
        generateExpr(idx->array.get());
        output << "[";
        generateExpr(idx->index.get());
        output << "]";
    }

    void CodeGeneratorCore::genObjectCtor(const ObjectCtorExpr *ctor)
    {
        output << "([&]() -> Value { Value _o = Value::makeObject(\"" << ctor->className << "\");";
        for (const auto &arg : ctor->args)
        {
            output << "_o[\"" << arg.first << "\"] = ";
            generateExpr(arg.second.get());
            output << "; ";
        }
        output << "return _o; })()";
    }

    void CodeGeneratorCore::genRange(const RangeExpr *rng)
    {
        output << "([&]() -> Value {\n";
        indentLevel++;
        output << string(indentLevel * 4, ' ') << "std::vector<Value> _r;\n";
        output << string(indentLevel * 4, ' ') << "long long _si = (long long)(";
        generateExpr(rng->start.get());
        output << ");\n";
        output << string(indentLevel * 4, ' ') << "long long _ei = (long long)(";
        generateExpr(rng->end.get());
        output << ");\n";
        output << string(indentLevel * 4, ' ') << "long long _sti = ";
        if (rng->step)
        {
            output << "(long long)(";
            generateExpr(rng->step.get());
            output << ");\n";
        }
        else
            output << "1ll;\n";
        output << string(indentLevel * 4, ' ') << "if (_sti == 0) _sti = 1ll;\n";
        output << string(indentLevel * 4, ' ') << "for (long long _i = _si; (_sti > 0 ? _i <= _ei : _i >= _ei); _i += _sti) {\n";
        indentLevel++;
        output << string(indentLevel * 4, ' ') << "Value _cur = _i;\n";
        if (!rng->filterFunc.empty())
        {
            output << string(indentLevel * 4, ' ') << "if (!(bool)(" << rng->filterFunc << "(_cur))) continue;\n";
        }
        output << string(indentLevel * 4, ' ') << "_r.push_back(_cur);\n";
        indentLevel--;
        output << string(indentLevel * 4, ' ') << "}\n";
        output << string(indentLevel * 4, ' ') << "return Value(_r);\n";
        indentLevel--;
        output << string(indentLevel * 4, ' ') << "})()";
    }

    void CodeGeneratorCore::genTernary(const TernaryExpr *te)
    {
        output << "((bool)(";
        generateExpr(te->cond.get());
        output << ") ? (Value)(";
        generateExpr(te->trueExpr.get());
        output << ") : (Value)(";
        generateExpr(te->falseExpr.get());
        output << "))";
    }

    void CodeGeneratorCore::genIs(const IsExpr *isx)
    {
        if (isx->typeName == "class")
        {
            output << "(Value)(";
            output << "[&](const Value& _v) -> bool {\n";
            indentLevel++;
            output << string(indentLevel * 4, ' ') << "static const char* _builtins[] = {\"int\",\"double\",\"string\",\"bool\",\"color\",\"array\",\"map\",\"handle\",\"value\"};\n";
            output << string(indentLevel * 4, ' ') << "for (auto _s : _builtins) if (_v.typeName == _s) return false;\n";
            if (classInfo && !classInfo->empty())
            {
                output << string(indentLevel * 4, ' ') << "static const char* _classes[] = {";
                bool first = true;
                for (const auto &kv : *classInfo)
                {
                    if (!first) output << ",";
                    output << "\"" << kv.first << "\"";
                    first = false;
                }
                output << "};\n";
                output << string(indentLevel * 4, ' ') << "for (auto _s : _classes) if (_v.typeName == _s) return true;\n";
            }
            output << string(indentLevel * 4, ' ') << "return false;\n";
            indentLevel--;
            output << string(indentLevel * 4, ' ') << "}(";
            generateExpr(isx->target.get());
            output << "))";
        }
        else
        {
            output << "(Value)(((Value)(";
            generateExpr(isx->target.get());
            output << ")).typeName == \"" << isx->typeName << "\")";
        }
    }

    void CodeGeneratorCore::genTherebe(const TherebeExpr *tb)
    {
        if (tb->kind == "class")
        {
            bool found = false;
            if (classInfo && classInfo->count(tb->name))
                found = true;
            output << "(Value)(" << (found ? "true" : "false")
                   << ") /* therebe(class, " << tb->name << ") */";
        }
        else
        {
            bool found = false;
            if (classInfo)
            {
                for (const auto &kv : *classInfo)
                {
                    if (kv.second.methods.count(tb->name))
                    {
                        found = true;
                        break;
                    }
                }
            }
            if (!found && topLevelFuncs && topLevelFuncs->count(tb->name))
                found = true;
            output << "(Value)(" << (found ? "true" : "false")
                   << ") /* therebe(" << tb->kind << ", " << tb->name << ") */";
        }
    }

    void CodeGeneratorCore::genHave(const HaveExpr *hv)
    {
        std::string memberName = hv->member;
        if (!memberName.empty() && memberName[0] == '.')
            memberName = memberName.substr(1);
        bool hasField = false;
        bool hasMethod = false;
        if (classInfo && classInfo->count(hv->className))
        {
            const auto &info = classInfo->at(hv->className);
            hasField = info.fields.count(memberName) > 0;
            hasMethod = info.methods.count(memberName) > 0;
        }
        output << "(Value)(" << (hasField || hasMethod ? "true" : "false")
               << ") /* have(" << hv->className << ", " << hv->member << ") */";
    }

    void CodeGeneratorCore::genListComp(const ListComprehensionExpr *lc)
    {
        output << "([&]() -> Value {\n";
        indentLevel++;
        output << string(indentLevel * 4, ' ') << "std::vector<Value> _lcr;\n";
        output << string(indentLevel * 4, ' ') << "Value _lcit = ";
        generateExpr(lc->iterable.get());
        output << ";\n";
        output << string(indentLevel * 4, ' ') << "if (_lcit.typeName == \"array\") {\n";
        indentLevel++;
        output << string(indentLevel * 4, ' ') << "for (size_t _lci = 0; _lci < _lcit.arrayVal.size(); _lci++) {\n";
        indentLevel++;
        output << string(indentLevel * 4, ' ') << "Value " << lc->varName << " = _lcit.arrayVal[_lci];\n";
        if (lc->whereExpr)
        {
            output << string(indentLevel * 4, ' ') << "if (!(bool)(";
            generateExpr(lc->whereExpr.get());
            output << ")) continue;\n";
        }
        output << string(indentLevel * 4, ' ') << "_lcr.push_back(Value(";
        generateExpr(lc->outputExpr.get());
        output << "));\n";
        indentLevel--;
        output << string(indentLevel * 4, ' ') << "}\n";
        indentLevel--;
        output << string(indentLevel * 4, ' ') << "}\n";
        output << string(indentLevel * 4, ' ') << "return Value(_lcr);\n";
        indentLevel--;
        output << string(indentLevel * 4, ' ') << "})()";
    }

    // ============================================================
    //  语句生成：genXxx
    // ============================================================

    void CodeGeneratorCore::genVarDecl(const VarDeclStmt *varDecl)
    {
        std::string actualType = scope && usingDirectives
            ? generateVarDeclType(varDecl->varType, *usingDirectives)
            : generateVarDeclType(varDecl->varType, {});
        bool isCustomType = (actualType == "Value");

        std::string castSuffix;
        if (varDecl->init)
        {
            std::string resolvedBase = resolveType(varDecl->varType,
                (scope && usingDirectives) ? *usingDirectives : std::map<std::string, std::string>{});
            if (resolvedBase == "int")         castSuffix = ".asInt()";
            else if (resolvedBase == "double") castSuffix = ".asFloat()";
            else if (resolvedBase == "bool")   castSuffix = ".asBool()";
            else if (resolvedBase == "string") castSuffix = ".asString()";
        }
        addLine(actualType + " " + varDecl->varName + " = ");
        if (varDecl->init)
        {
            bool needsCast = !castSuffix.empty();
            if (needsCast) output << "Value(";
            generateExpr(varDecl->init.get());
            if (needsCast) output << ")";
            if (!castSuffix.empty()) output << castSuffix;
        }
        else
        {
            output << "nullptr";
        }
        output << ";\n";
        if (isCustomType && scope)
            (*scope)[varDecl->varName] = varDecl->varType;
    }

    void CodeGeneratorCore::genExprStmt(const ExprStmt *exprStmt)
    {
        if (exprStmt->expr)
        {
            generateExpr(exprStmt->expr.get());
            output << ";\n";
        }
    }

    void CodeGeneratorCore::genIf(const IfStmt *ifStmt)
    {
        output << string(indentLevel * 4, ' ') << "if (";
        generateExpr(ifStmt->cond.get());
        output << ") {\n";
        indentLevel++;
        for (const auto &s : ifStmt->thenBody)
            generateStmt(s.get());
        indentLevel--;
        addLine("}");
        if (!ifStmt->elseBody.empty())
        {
            addLine("else {");
            indentLevel++;
            for (const auto &s : ifStmt->elseBody)
                generateStmt(s.get());
            indentLevel--;
            addLine("}");
        }
    }

    void CodeGeneratorCore::genReturn(const ReturnStmt *ret)
    {
        if (ret->value)
        {
            output << string(indentLevel * 4, ' ') << "return ";
            generateExpr(ret->value.get());
            output << ";\n";
        }
        else
        {
            addLine("return;");
        }
    }

    void CodeGeneratorCore::genBlock(const BlockStmt *block)
    {
        addLine("{");
        indentLevel++;
        for (const auto &s : block->statements)
            generateStmt(s.get());
        indentLevel--;
        addLine("}");
    }

    void CodeGeneratorCore::genFor(const ForStmt *forStmt)
    {
        const std::string &vt = forStmt->varType;
        std::string cppType = "Value";
        std::string castPrefix = "", castSuffix = "";
        bool isCustomType = false;
        std::string customTypeName;

        if (vt.empty() || vt == "value" || vt == "Value")
            cppType = "Value";
        else if (vt == "int")
        {
            cppType = "int";
            castPrefix = "(int)(double)("; castSuffix = ")";
        }
        else if (vt == "double")
        {
            cppType = "double";
            castPrefix = "(double)("; castSuffix = ")";
        }
        else if (vt == "string" || vt == "std::string")
            cppType = "std::string";
        else if (vt == "bool")
        {
            cppType = "bool";
            castPrefix = "(bool)("; castSuffix = ")";
        }
        else
        {
            cppType = "Value";
            isCustomType = true;
            customTypeName = vt;
        }

        addLine("{");
        indentLevel++;

        output << string(indentLevel * 4, ' ') << "Value _it = ";
        generateExpr(forStmt->iterable.get());
        output << ";\n";
        output << string(indentLevel * 4, ' ') << "auto& _arr = _it.arrayVal;\n";
        output << string(indentLevel * 4, ' ') << "for (size_t _k = 0; _k < _arr.size(); ++_k) {\n";
        indentLevel++;
        output << string(indentLevel * 4, ' ') << "Value _e = _arr[_k];\n";

        if (cppType == "std::string")
            output << cppType << " " << forStmt->varName << " = _e.toString();\n";
        else
            output << cppType << " " << forStmt->varName << " = "
                   << castPrefix << "_e" << castSuffix << ";\n";

        if (isCustomType && scope)
            (*scope)[forStmt->varName] = customTypeName;

        for (const auto &s : forStmt->body)
            generateStmt(s.get());

        if (isCustomType && scope)
            scope->erase(forStmt->varName);

        indentLevel--;
        output << string(indentLevel * 4, ' ') << "}\n";
        indentLevel--;
        addLine("}");
    }

    void CodeGeneratorCore::genWhile(const WhileStmt *whileStmt)
    {
        output << string(indentLevel * 4, ' ') << "while (";
        generateExpr(whileStmt->cond.get());
        output << ") {\n";
        indentLevel++;
        for (const auto &s : whileStmt->body)
            generateStmt(s.get());
        indentLevel--;
        addLine("}");
    }

    void CodeGeneratorCore::genThrow(const ThrowStmt *throwStmt)
    {
        output << string(indentLevel * 4, ' ') << "throw ";
        generateExpr(throwStmt->value.get());
        output << ";\n";
    }

    void CodeGeneratorCore::genTry(const TryStmt *tryStmt)
    {
        addLine("try {");
        indentLevel++;
        for (const auto &s : tryStmt->tryBody)
            generateStmt(s.get());
        indentLevel--;
        addLine("} catch (const char* " + tryStmt->catchVar + ") {");
        indentLevel++;
        for (const auto &s : tryStmt->catchBody)
            generateStmt(s.get());
        indentLevel--;
        addLine("}");
    }

    void CodeGeneratorCore::genDefer(const DeferStmt *defer)
    {
        std::string deferId = std::to_string(m_deferCounter++);
        std::string guardName = "__dguard_" + deferId;
        std::string cleanupName = "__dcleanup_" + deferId;
        addLine("// defer: scheduled cleanup");
        addLine("auto " + cleanupName + " = [&]() {");
        indentLevel++;
        generateStmt(defer->body.get());
        indentLevel--;
        addLine("};");
        addLine("auto " + guardName + " = std::shared_ptr<void>((void*)1, [" + cleanupName + "](void*) { " + cleanupName + "(); });");
        addLine("(void)" + guardName + ";");
    }

    void CodeGeneratorCore::genExpect(const ExpectStmt *expect)
    {
        addLine("if (!(");
        generateExpr(expect->condition.get());
        addLine(")) {");
        indentLevel++;
        if (expect->message)
        {
            addLine("std::string __expect_msg = ");
            generateExpr(expect->message.get());
            addLine(";");
            addLine("throw std::runtime_error(__expect_msg);");
        }
        else
        {
            addLine("throw std::runtime_error(\"expect condition failed\");");
        }
        indentLevel--;
        addLine("}");
    }

    void CodeGeneratorCore::genWhen(const WhenStmt *when)
    {
        std::string whenId = std::to_string(m_whenCounter++);
        std::string resultName = "__when_result_" + whenId;
        std::string targetName = "__when_target_" + whenId;
        addLine("Value " + resultName + ";");
        addLine("{");
        indentLevel++;
        addLine("Value " + targetName + " = ");
        generateExpr(when->target.get());
        addLine(";");
        bool first = true;
        for (const auto &c : when->cases)
        {
            if (c.typePattern == "else")
            {
                addLine("else {");
            }
            else
            {
                if (first) addLine("if ");
                else addLine("else if ");
                first = false;
                addLine("((std::string)" + targetName + ".typeName == \"" + c.typePattern + "\") {");
            }
            indentLevel++;
            addLine(resultName + " = ");
            generateExpr(c.result.get());
            addLine(";");
            indentLevel--;
            addLine("}");
        }
        indentLevel--;
        addLine("}");
    }

    // ============================================================
    //  调用收集
    // ============================================================

    void CodeGeneratorCore::collectCalls(const Expr *expr, std::set<std::string> &used)
    {
        if (!expr) return;

        if (auto *call = dynamic_cast<const CallExpr *>(expr))
        {
            used.insert(call->callee);
            for (const auto &arg : call->args)
                collectCalls(arg.get(), used);
            return;
        }
        if (auto *bin = dynamic_cast<const BinaryExpr *>(expr))
        {
            collectCalls(bin->left.get(), used);
            collectCalls(bin->right.get(), used);
            return;
        }
        if (auto *unary = dynamic_cast<const UnaryExpr *>(expr))
        {
            collectCalls(unary->operand.get(), used);
            return;
        }
        if (auto *array = dynamic_cast<const ArrayExpr *>(expr))
        {
            for (const auto &elem : array->elements)
                collectCalls(elem.get(), used);
            return;
        }
        if (auto *idx = dynamic_cast<const IndexExpr *>(expr))
        {
            collectCalls(idx->array.get(), used);
            collectCalls(idx->index.get(), used);
            return;
        }
        if (auto *rng = dynamic_cast<const RangeExpr *>(expr))
        {
            collectCalls(rng->start.get(), used);
            collectCalls(rng->end.get(), used);
            collectCalls(rng->step.get(), used);
            if (!rng->filterFunc.empty())
                used.insert(rng->filterFunc);
            return;
        }
        if (auto *ctor = dynamic_cast<const ObjectCtorExpr *>(expr))
        {
            for (const auto &a : ctor->args)
                collectCalls(a.second.get(), used);
            return;
        }
        if (auto *lc = dynamic_cast<const ListComprehensionExpr *>(expr))
        {
            collectCalls(lc->outputExpr.get(), used);
            collectCalls(lc->iterable.get(), used);
            collectCalls(lc->whereExpr.get(), used);
            return;
        }
        if (auto *te = dynamic_cast<const TernaryExpr *>(expr))
        {
            collectCalls(te->cond.get(), used);
            collectCalls(te->trueExpr.get(), used);
            collectCalls(te->falseExpr.get(), used);
            return;
        }
        if (auto *isx = dynamic_cast<const IsExpr *>(expr))
        {
            collectCalls(isx->target.get(), used);
            return;
        }
    }

    void CodeGeneratorCore::collectCalls(const Stmt *stmt, std::set<std::string> &used)
    {
        if (!stmt) return;

        if (auto *expr = dynamic_cast<const ExprStmt *>(stmt))
        {
            collectCalls(expr->expr.get(), used);
            return;
        }
        if (auto *varDecl = dynamic_cast<const VarDeclStmt *>(stmt))
        {
            collectCalls(varDecl->init.get(), used);
            return;
        }
        if (auto *ifStmt = dynamic_cast<const IfStmt *>(stmt))
        {
            collectCalls(ifStmt->cond.get(), used);
            for (const auto &s : ifStmt->thenBody) collectCalls(s.get(), used);
            for (const auto &s : ifStmt->elseBody) collectCalls(s.get(), used);
            return;
        }
        if (auto *block = dynamic_cast<const BlockStmt *>(stmt))
        {
            for (const auto &s : block->statements) collectCalls(s.get(), used);
            return;
        }
        if (auto *ret = dynamic_cast<const ReturnStmt *>(stmt))
        {
            collectCalls(ret->value.get(), used);
            return;
        }
        if (auto *forStmt = dynamic_cast<const ForStmt *>(stmt))
        {
            collectCalls(forStmt->iterable.get(), used);
            for (const auto &s : forStmt->body) collectCalls(s.get(), used);
            return;
        }
        if (auto *whileStmt = dynamic_cast<const WhileStmt *>(stmt))
        {
            collectCalls(whileStmt->cond.get(), used);
            for (const auto &s : whileStmt->body) collectCalls(s.get(), used);
            return;
        }
        if (auto *tryStmt = dynamic_cast<const TryStmt *>(stmt))
        {
            for (const auto &s : tryStmt->tryBody) collectCalls(s.get(), used);
            for (const auto &s : tryStmt->catchBody) collectCalls(s.get(), used);
            return;
        }
    }

    // ===== 动态类型系统生成 =====
    void CodeGeneratorCore::generateValueDefinition()
    {
        imports << "struct Value {\n";
        imports << "    std::string typeName = \"null\";\n";
        imports << "    long long intVal = 0;\n";
        imports << "    double floatVal = 0.0;\n";
        imports << "    std::string stringVal;\n";
        imports << "    bool boolVal = false;\n";
        imports << "    std::vector<Value> arrayVal;\n";
        imports << "    std::map<std::string, Value> mapVal;\n";
        imports << "    void* handleVal = nullptr;\n";
        // 基础构造
        imports << "    Value() : typeName(\"null\") {}\n";
        imports << "    Value(int v) : typeName(\"int\"), intVal(v) {}\n";
        imports << "    Value(long long v) : typeName(\"int\"), intVal(v) {}\n";
        imports << "    Value(double v) : typeName(\"double\"), floatVal(v) {}\n";
        imports << "    Value(const std::string& v) : typeName(\"string\"), stringVal(v) {}\n";
        imports << "    Value(const char* v) : typeName(\"string\"), stringVal(v) {}\n";
        imports << "    Value(bool v) : typeName(\"bool\"), boolVal(v) {}\n";
        imports << "    Value(const std::vector<Value>& v) : typeName(\"array\"), arrayVal(v) {}\n";
        imports << "    Value(const std::map<std::string, Value>& v) : typeName(\"map\"), mapVal(v) {}\n";
        // 动态构造
        imports << "    Value(const std::string& type, const std::string& v) : typeName(type), stringVal(v) {}\n";
        imports << "    static Value makeObject(const std::string& type) { Value v; v.typeName = type; return v; }\n";
        imports << "    static Value makeHandle(void* h) { Value v; v.typeName = \"handle\"; v.handleVal = h; return v; }\n";
        imports << "    static Value makeFunction(const std::string& name) { Value v; v.typeName = \"function\"; v.stringVal = name; return v; }\n";
        imports << "    static Value makeArray(const std::string& type, const std::vector<Value>& v) { Value r; r.typeName = type; r.arrayVal = v; return r; }\n";
        // 类型判断
        imports << "    bool is(const std::string& type) const { return typeName == type; }\n";
        imports << "    bool isNull() const { return typeName == \"null\"; }\n";
        imports << "    bool isInt() const { return typeName == \"int\"; }\n";
        imports << "    bool isFloat() const { return typeName == \"double\"; }\n";
        imports << "    bool isString() const { return typeName == \"string\"; }\n";
        imports << "    bool isBool() const { return typeName == \"bool\"; }\n";
        imports << "    bool isArray() const { return typeName == \"array\"; }\n";
        imports << "    bool isContainer() const { return typeName == \"container\" || typeName == \"array\"; }\n";
        imports << "    bool isMap() const { return typeName == \"map\"; }\n";
        imports << "    bool isHandle() const { return typeName == \"handle\"; }\n";
        imports << "    bool isColor() const { return typeName == \"color\"; }\n";
        imports << "    bool isFunction() const { return typeName == \"function\"; }\n";
        imports << "    bool isObject() const { return typeName != \"null\" && typeName != \"int\" && typeName != \"double\" && typeName != \"string\" && typeName != \"bool\" && typeName != \"array\" && typeName != \"container\" && typeName != \"map\" && typeName != \"handle\" && typeName != \"color\" && typeName != \"function\"; }\n";
        // 标量转换
        imports << "    int asInt() const { return (int)intVal; }\n";
        imports << "    double asFloat() const { return floatVal; }\n";
        imports << "    std::string asString() const { return stringVal; }\n";
        imports << "    bool asBool() const { return boolVal; }\n";
        imports << "    std::vector<Value> asArray() const { return arrayVal; }\n";
        imports << "    void* asHandle() const { return handleVal; }\n";
        // 成员访问（动态，object/map/font 等通用）
        imports << "    Value& operator[](const std::string& key) {\n";
        imports << "        if (typeName == \"handle\" && handleVal) {\n";
        imports << "            if (key == \"text\") {\n";
        imports << "                static thread_local std::string _tmp;\n";
        imports << "                int len = GetWindowTextLengthA((HWND)handleVal);\n";
        imports << "                _tmp.resize(len);\n";
        imports << "                GetWindowTextA((HWND)handleVal, &_tmp[0], len + 1);\n";
        imports << "                stringVal = _tmp;\n";
        imports << "                typeName = \"string\";\n";
        imports << "                return *this;\n";
        imports << "            }\n";
        imports << "        }\n";
        imports << "        return mapVal[key];\n";
        imports << "    }\n";
        imports << "    const Value& operator[](const std::string& key) const { return mapVal.at(key); }\n";
        imports << "    Value& operator[](size_t index) { return arrayVal[index]; }\n";
        imports << "    bool has(const std::string& key) const { return mapVal.find(key) != mapVal.end(); }\n";
        // toString
        imports << "    std::string toString() const {\n";
        imports << "        std::ostringstream oss;\n";
        imports << "        if (typeName == \"null\") return \"null\";\n";
        imports << "        if (typeName == \"int\") return std::to_string(intVal);\n";
        imports << "        if (typeName == \"double\") return std::to_string(floatVal);\n";
        imports << "        if (typeName == \"string\" || typeName == \"color\") return stringVal;\n";
        imports << "        if (typeName == \"bool\") return boolVal ? \"true\" : \"false\";\n";
        imports << "        if (typeName == \"array\" || typeName == \"container\") {\n";
        imports << "            oss << \"[\";\n";
        imports << "            for (size_t i = 0; i < arrayVal.size(); i++) { if (i) oss << \", \"; oss << arrayVal[i].toString(); }\n";
        imports << "            oss << \"]\";\n";
        imports << "            return oss.str();\n";
        imports << "        }\n";
        imports << "        if (typeName == \"map\" || isObject()) {\n";
        imports << "            oss << \"{\";\n";
        imports << "            bool first = true;\n";
        imports << "            for (const auto& kv : mapVal) { if (!first) oss << \", \"; oss << kv.first << \": \" << kv.second.toString(); first = false; }\n";
        imports << "            oss << \"}\";\n";
        imports << "            return oss.str();\n";
        imports << "        }\n";
        imports << "        if (typeName == \"handle\") return \"[handle]\";\n";
        imports << "        if (typeName == \"function\") return \"[function:\" + stringVal + \"]\";\n";
        imports << "        return \"[\" + typeName + \"]\";\n";
        imports << "    }\n";
        imports << "    const char* c_str() const { return toString().c_str(); }\n";
        // operator+
        imports << "    Value operator+(const Value& other) const {\n";
        imports << "        if (isString() && other.isString()) return Value(stringVal + other.stringVal);\n";
        imports << "        if (isString()) return Value(stringVal + other.toString());\n";
        imports << "        if (other.isString()) return Value(toString() + other.stringVal);\n";
        // 混合数值类型：提升到 double
        imports << "        double a = isInt() ? (double)intVal : (isFloat() ? floatVal : 0.0);\n";
        imports << "        double b = other.isInt() ? (double)other.intVal : (other.isFloat() ? other.floatVal : 0.0);\n";
        imports << "        if ((isInt() || isFloat()) && (other.isInt() || other.isFloat()))\n";
        imports << "            return Value(a + b);\n";
        imports << "        return Value(toString() + other.toString());\n";
        imports << "    }\n";
        imports << "    bool operator==(const Value& other) const {\n";
        imports << "        if (typeName != other.typeName) return false;\n";
        imports << "        if (isInt()) return intVal == other.intVal;\n";
        imports << "        if (isFloat()) return floatVal == other.floatVal;\n";
        imports << "        if (isString() || isColor()) return stringVal == other.stringVal;\n";
        imports << "        if (isBool()) return boolVal == other.boolVal;\n";
        imports << "        return false;\n";
        imports << "    }\n";
        imports << "    bool operator!=(const Value& other) const { return !(*this == other); }\n";
        imports << "    bool operator<(const Value& other) const {\n";
        imports << "        if (isInt() && other.isInt()) return intVal < other.intVal;\n";
        imports << "        if (isFloat() && other.isFloat()) return floatVal < other.floatVal;\n";
        imports << "        if (isString() && other.isString()) return stringVal < other.stringVal;\n";
        imports << "        return false;\n";
        imports << "    }\n";
        imports << "    bool operator>(const Value& other) const { return other < *this; }\n";
        imports << "    bool operator<=(const Value& other) const { return !(other < *this); }\n";
        imports << "    bool operator>=(const Value& other) const { return !(*this < other); }\n";
        // 算术运算符: - * / %
        imports << "    Value operator-(const Value& other) const {\n";
        imports << "        if (isInt() && other.isInt()) return Value((long long)(intVal - other.intVal));\n";
        imports << "        double a = isInt() ? (double)intVal : (isFloat() ? floatVal : 0.0);\n";
        imports << "        double b = other.isInt() ? (double)other.intVal : (other.isFloat() ? other.floatVal : 0.0);\n";
        imports << "        return Value(a - b);\n";
        imports << "    }\n";
        imports << "    Value operator*(const Value& other) const {\n";
        imports << "        if (isInt() && other.isInt()) return Value((long long)(intVal * other.intVal));\n";
        imports << "        double a = isInt() ? (double)intVal : (isFloat() ? floatVal : 0.0);\n";
        imports << "        double b = other.isInt() ? (double)other.intVal : (other.isFloat() ? other.floatVal : 0.0);\n";
        imports << "        return Value(a * b);\n";
        imports << "    }\n";
        imports << "    Value operator/(const Value& other) const {\n";
        imports << "        double a = isInt() ? (double)intVal : (isFloat() ? floatVal : 0.0);\n";
        imports << "        double b = other.isInt() ? (double)other.intVal : (other.isFloat() ? other.floatVal : 1.0);\n";
        imports << "        if (b == 0) return Value(0.0);\n";
        imports << "        return Value(a / b);\n";
        imports << "    }\n";
        imports << "    Value operator%(const Value& other) const {\n";
        imports << "        long long a = isInt() ? intVal : (long long)(isFloat() ? floatVal : 0);\n";
        imports << "        long long b = other.isInt() ? other.intVal : (long long)(other.isFloat() ? other.floatVal : 1);\n";
        imports << "        if (b == 0) return Value(0ll);\n";
        imports << "        return Value((long long)(a % b));\n";
        imports << "    }\n";
        imports << "    Value operator-() const {\n";
        imports << "        if (isInt()) return Value((long long)(-intVal));\n";
        imports << "        if (isFloat()) return Value(-floatVal);\n";
        imports << "        return Value(0);\n";
        imports << "    }\n";
        // 显式类型转换
        imports << "    explicit operator int() const { return asInt(); }\n";
        imports << "    explicit operator double() const { return asFloat(); }\n";
        imports << "    explicit operator bool() const { return asBool(); }\n";
        imports << "    explicit operator std::string() const { return asString(); }\n";
        imports << "};\n\n";
        imports << "inline Value operator+(const char* lhs, const Value& rhs) { return Value(std::string(lhs) + rhs.toString()); }\n";
        imports << "inline Value operator+(const std::string& lhs, const Value& rhs) { return Value(lhs + rhs.toString()); }\n\n";
    }

} // namespace Paper6
