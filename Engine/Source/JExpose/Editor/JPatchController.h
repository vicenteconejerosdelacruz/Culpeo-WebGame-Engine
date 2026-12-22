#define JEXPOSE_ATT_PATCH

#define JCLASS(CLASS,GETJOBJECTS) \
    using namespace Editor;\
    using jclassFlags = CLASS::CLASS##_UpdateFlags;\
    size_t fromEditor=0ULL;
#define JTYPE(TYPE,VALUE)
#define JCONTROLLER(CONTROLLER) \
    nlohmann::json baseTemplate = {{ "controllers", {{ #CONTROLLER, {}}}}};\
    auto patchController = [](nlohmann::json& object, nlohmann::json patch)\
    {\
        object.at("controllers").at(#CONTROLLER).merge_patch(patch);\
    };
#define JEXPOSE(TYPE,ATT,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    fromEditor=0ULL;\
    if(dirty(jclassFlags::Update_##ATT,&fromEditor))\
    {\
        if(fromEditor)\
        {\
            nlohmann::json instance = nlohmann::json::parse(baseTemplate.dump());\
            patchController(instance, {{#ATT, this->at(#ATT) }});\
            Call("PatchSceneObject", sceneObject.uuid(), instance.dump());\
            do { \
                auto _cbIt = fromEditorCallbacks.find(jclassFlags::Update_##ATT); \
                if (_cbIt != fromEditorCallbacks.end()) { \
                    try { \
                        _cbIt->second(); \
                    } catch (const std::exception& e) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": " << e.what() << std::endl; \
                    } catch (...) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": unknown exception" << std::endl; \
                    } \
                } \
            } while (0); \
        }\
        clean(jclassFlags::Update_##ATT);\
    }

#define JEXPOSE_CALLBACK(TYPE,ATT,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    fromEditor=0ULL;\
    if(dirty(jclassFlags::Update_##ATT,&fromEditor))\
    {\
        if(fromEditor)\
        {\
            nlohmann::json instance = nlohmann::json::parse(baseTemplate.dump());\
            patchController(instance, {{#ATT, this->at(#ATT) }});\
            Call("PatchSceneObject", sceneObject.uuid(), instance.dump());\
            do { \
                auto _cbIt = fromEditorCallbacks.find(jclassFlags::Update_##ATT); \
                if (_cbIt != fromEditorCallbacks.end()) { \
                    try { \
                        _cbIt->second(); \
                    } catch (const std::exception& e) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": " << e.what() << std::endl; \
                    } catch (...) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": unknown exception" << std::endl; \
                    } \
                } \
            } while (0); \
        }\
        clean(jclassFlags::Update_##ATT);\
    }

#define JEXPOSE_TRANSFORM(TYPE,ATT,TOTYPE,FROMTYPE,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    fromEditor=0ULL;\
    if(dirty(jclassFlags::Update_##ATT,&fromEditor))\
    {\
        if(fromEditor)\
        {\
            nlohmann::json instance = nlohmann::json::parse(baseTemplate.dump());\
            patchController(instance, {{#ATT, this->at(#ATT) }});\
            Call("PatchSceneObject", sceneObject.uuid(), instance.dump());\
            do { \
                auto _cbIt = fromEditorCallbacks.find(jclassFlags::Update_##ATT); \
                if (_cbIt != fromEditorCallbacks.end()) { \
                    try { \
                        _cbIt->second(); \
                    } catch (const std::exception& e) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": " << e.what() << std::endl; \
                    } catch (...) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": unknown exception" << std::endl; \
                    } \
                } \
            } while (0); \
        }\
        clean(jclassFlags::Update_##ATT);\
    }

#define JEXPOSE_TRANSFORM_CALLBACK(TYPE,ATT,TOTYPE,FROMTYPE,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    fromEditor=0ULL;\
    if(dirty(jclassFlags::Update_##ATT,&fromEditor))\
    {\
        if(fromEditor)\
        {\
            nlohmann::json instance = nlohmann::json::parse(baseTemplate.dump());\
            patchController(instance, {{#ATT, this->at(#ATT) }});\
            Call("PatchSceneObject", sceneObject.uuid(), instance.dump());\
            do { \
                auto _cbIt = fromEditorCallbacks.find(jclassFlags::Update_##ATT); \
                if (_cbIt != fromEditorCallbacks.end()) { \
                    try { \
                        _cbIt->second(); \
                    } catch (const std::exception& e) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": " << e.what() << std::endl; \
                    } catch (...) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": unknown exception" << std::endl; \
                    } \
                } \
            } while (0); \
        }\
        clean(jclassFlags::Update_##ATT);\
    }

#define JEXPOSE_ENUM(TYPE,ATT,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    fromEditor=0ULL;\
    if(dirty(jclassFlags::Update_##ATT,&fromEditor))\
    {\
        if(fromEditor)\
        {\
            nlohmann::json instance = nlohmann::json::parse(baseTemplate.dump());\
            patchController(instance, {{#ATT, this->at(#ATT) }});\
            Call("PatchSceneObject", sceneObject.uuid(), instance.dump());\
            do { \
                auto _cbIt = fromEditorCallbacks.find(jclassFlags::Update_##ATT); \
                if (_cbIt != fromEditorCallbacks.end()) { \
                    try { \
                        _cbIt->second(); \
                    } catch (const std::exception& e) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": " << e.what() << std::endl; \
                    } catch (...) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": unknown exception" << std::endl; \
                    } \
                } \
            } while (0); \
        }\
        clean(jclassFlags::Update_##ATT);\
    }

#define JEXPOSE_VECTOR(TYPE,ATT,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    fromEditor=0ULL;\
    if(dirty(jclassFlags::Update_##ATT,&fromEditor))\
    {\
        if(fromEditor)\
        {\
            nlohmann::json instance = nlohmann::json::parse(baseTemplate.dump());\
            patchController(instance, {{#ATT, this->at(#ATT) }});\
            Call("PatchSceneObject", sceneObject.uuid(), instance.dump());\
            do { \
                auto _cbIt = fromEditorCallbacks.find(jclassFlags::Update_##ATT); \
                if (_cbIt != fromEditorCallbacks.end()) { \
                    try { \
                        _cbIt->second(); \
                    } catch (const std::exception& e) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": " << e.what() << std::endl; \
                    } catch (...) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": unknown exception" << std::endl; \
                    } \
                } \
            } while (0); \
        }\
        clean(jclassFlags::Update_##ATT);\
    }

#define JEXPOSE_VECTOR_TRANSFORM(TYPE,ATT,TOTYPE,FROMTYPE,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    fromEditor=0ULL;\
    if(dirty(jclassFlags::Update_##ATT,&fromEditor))\
    {\
        if(fromEditor)\
        {\
            nlohmann::json instance = nlohmann::json::parse(baseTemplate.dump());\
            patchController(instance, {{#ATT, this->at(#ATT) }});\
            Call("PatchSceneObject", sceneObject.uuid(), instance.dump());\
            do { \
                auto _cbIt = fromEditorCallbacks.find(jclassFlags::Update_##ATT); \
                if (_cbIt != fromEditorCallbacks.end()) { \
                    try { \
                        _cbIt->second(); \
                    } catch (const std::exception& e) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": " << e.what() << std::endl; \
                    } catch (...) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": unknown exception" << std::endl; \
                    } \
                } \
            } while (0); \
        }\
        clean(jclassFlags::Update_##ATT);\
    }

#define JEXPOSE_SET(TYPE,ATT,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    fromEditor=0ULL;\
    if(dirty(jclassFlags::Update_##ATT,&fromEditor))\
    {\
        if(fromEditor)\
        {\
            nlohmann::json instance = nlohmann::json::parse(baseTemplate.dump());\
            patchController(instance, {{#ATT, this->at(#ATT) }});\
            Call("PatchSceneObject", sceneObject.uuid(), instance.dump());\
            do { \
                auto _cbIt = fromEditorCallbacks.find(jclassFlags::Update_##ATT); \
                if (_cbIt != fromEditorCallbacks.end()) { \
                    try { \
                        _cbIt->second(); \
                    } catch (const std::exception& e) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": " << e.what() << std::endl; \
                    } catch (...) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": unknown exception" << std::endl; \
                    } \
                } \
            } while (0); \
        }\
        clean(jclassFlags::Update_##ATT);\
    }

#define JEXPOSE_MAP_TRANSFORM(KEYTYPE,VALUETYPE,ATT,TOTYPE,FROMTYPE,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    fromEditor=0ULL;\
    if(dirty(jclassFlags::Update_##ATT,&fromEditor))\
    {\
        if(fromEditor)\
        {\
            nlohmann::json instance = nlohmann::json::parse(baseTemplate.dump());\
            patchController(instance, {{#ATT, this->at(#ATT) }});\
            Call("PatchSceneObject", sceneObject.uuid(), instance.dump());\
            do { \
                auto _cbIt = fromEditorCallbacks.find(jclassFlags::Update_##ATT); \
                if (_cbIt != fromEditorCallbacks.end()) { \
                    try { \
                        _cbIt->second(); \
                    } catch (const std::exception& e) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": " << e.what() << std::endl; \
                    } catch (...) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": unknown exception" << std::endl; \
                    } \
                } \
            } while (0); \
        }\
        clean(jclassFlags::Update_##ATT);\
    }

#define JEXPOSE_MAP_OBJECT(TYPE, ATT,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE)\
    fromEditor=0ULL;\
    if(dirty(jclassFlags::Update_##ATT,&fromEditor))\
    {\
        if(fromEditor)\
        {\
            nlohmann::json instance = nlohmann::json::parse(baseTemplate.dump());\
            patchController(instance, {{#ATT, this->at(#ATT) }});\
            Call("PatchSceneObject", sceneObject.uuid(), instance.dump());\
            do { \
                auto _cbIt = fromEditorCallbacks.find(jclassFlags::Update_##ATT); \
                if (_cbIt != fromEditorCallbacks.end()) { \
                    try { \
                        _cbIt->second(); \
                    } catch (const std::exception& e) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": " << e.what() << std::endl; \
                    } catch (...) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": unknown exception" << std::endl; \
                    } \
                } \
            } while (0); \
        }\
        clean(jclassFlags::Update_##ATT);\
    }

#define JEXPOSE_VECTOR_OBJECT(TYPE, ATT,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    fromEditor=0ULL;\
    if(dirty(jclassFlags::Update_##ATT,&fromEditor))\
    {\
        if(fromEditor)\
        {\
            nlohmann::json instance = nlohmann::json::parse(baseTemplate.dump());\
            patchController(instance, {{#ATT, this->at(#ATT) }});\
            Call("PatchSceneObject", sceneObject.uuid(), instance.dump());\
            do { \
                auto _cbIt = fromEditorCallbacks.find(jclassFlags::Update_##ATT); \
                if (_cbIt != fromEditorCallbacks.end()) { \
                    try { \
                        _cbIt->second(); \
                    } catch (const std::exception& e) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": " << e.what() << std::endl; \
                    } catch (...) { \
                        std::cerr << "[fromEditorCallbacks] FAIL " #ATT ": unknown exception" << std::endl; \
                    } \
                } \
            } while (0); \
        }\
        clean(jclassFlags::Update_##ATT);\
    }

#define JEXPOSE_FLAG(ATT, INITIAL, GETFLAGSVALUESFUNCTION,UPDATEMASK,REQUIREDTOCREATE) \
    fromEditor=0ULL;\
    if(dirty(jclassFlags::Update_##ATT,&fromEditor))\
    {\
        if(fromEditor)\
        {\
            nlohmann::json instance = nlohmann::json::parse(baseTemplate.dump());\
            patchController(instance, {{#ATT, this->at(#ATT) }});\
            Call("PatchSceneObject", sceneObject.uuid(), instance.dump());\
        }\
        clean(jclassFlags::Update_##ATT);\
    }

#define JPREVIEW(NAME,JEDVALUETYPE)
#define JTRACKUUID(CLASS,NAME,LIMIT,COND)
