#define JEXPOSE_EDITOR_WRITE_META

#define JCLASS(CLASS,GETJOBJECTS) if(!j.contains("_meta")) j["_meta"]=nlohmann::json::array({});
#define JTYPE(TYPE,VALUE)
#define JCONTROLLER(CONTROLLER)
#define JEXPOSE(TYPE,ATT,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    {\
        nlohmann::json obj = { {"name", #ATT}, { "type", #JEDVALUETYPE } };\
        j.at("_meta").push_back(obj);\
    }
#define JEXPOSE_CALLBACK(TYPE,ATT,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    {\
        nlohmann::json obj = { {"name", #ATT}, { "type", #JEDVALUETYPE } };\
        j.at("_meta").push_back(obj);\
    }
#define JEXPOSE_TRANSFORM(TYPE,ATT,TOTYPE,FROMTYPE,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    {\
        nlohmann::json obj = { {"name", #ATT}, { "type", #JEDVALUETYPE } };\
        j.at("_meta").push_back(obj);\
    }
#define JEXPOSE_TRANSFORM_CALLBACK(TYPE,ATT,TOTYPE,FROMTYPE,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    {\
        nlohmann::json obj = { {"name", #ATT}, { "type", #JEDVALUETYPE } };\
        j.at("_meta").push_back(obj);\
    }
#define JEXPOSE_ENUM(TYPE,ATT,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    {\
        nlohmann::json obj = { {"name", #ATT}, { "type", #JEDVALUETYPE }, {"values", nostd::GetKeysFromMap(StringTo##TYPE) } };\
        j.at("_meta").push_back(obj);\
    }
#define JEXPOSE_VECTOR(TYPE,ATT,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    {\
        nlohmann::json obj = { {"name", #ATT}, { "type", #JEDVALUETYPE } };\
        j.at("_meta").push_back(obj);\
    }
#define JEXPOSE_VECTOR_TRANSFORM(TYPE,ATT,TOTYPE,FROMTYPE,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    {\
        nlohmann::json obj = { {"name", #ATT}, { "type", #JEDVALUETYPE } };\
        j.at("_meta").push_back(obj);\
    }
#define JEXPOSE_SET(TYPE,ATT,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    {\
        nlohmann::json obj = { {"name", #ATT}, { "type", #JEDVALUETYPE } };\
        j.at("_meta").push_back(obj);\
    }
#define JEXPOSE_MAP_TRANSFORM(KEYTYPE,VALUETYPE,ATT,TOTYPE,FROMTYPE,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    {\
        nlohmann::json obj = { {"name", #ATT}, { "type", #JEDVALUETYPE } };\
        j.at("_meta").push_back(obj);\
    }
#define JEXPOSE_MAP_OBJECT(TYPE, ATT,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    {\
        nlohmann::json obj = { {"name", #ATT}, { "type", #JEDVALUETYPE } };\
        j.at("_meta").push_back(obj);\
    }
#define JEXPOSE_VECTOR_OBJECT(TYPE, ATT,INITIAL,JEDVALUETYPE,UPDATEMASK,REQUIREDTOCREATE) \
    {\
        nlohmann::json obj = { {"name", #ATT}, { "type", #JEDVALUETYPE } };\
        j.at("_meta").push_back(obj);\
    }
#define JEXPOSE_FLAG(ATT, INITIAL, GETFLAGSVALUESFUNCTION,UPDATEMASK,REQUIREDTOCREATE) \
    {\
        nlohmann::json obj = { {"name", #ATT}, { "type", "jedv_t_flags" } };\
        j.at("_meta").push_back(obj);\
    }
#define JPREVIEW(NAME,JEDVALUETYPE)
#define JTRACKUUID(CLASS,NAME,LIMIT,COND)