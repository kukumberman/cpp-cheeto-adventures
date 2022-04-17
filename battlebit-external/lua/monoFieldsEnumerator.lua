LaunchMonoDataCollector()

json = require "json"

local dumpPath = string.format("C:/Users/User/Desktop/dump_%d_%s.json", os.time(), process)
local f = assert(io.open(dumpPath, "w"))

main()

function fieldToJson(field)
    local info = {
        name = field.name,
        offset = field.offset,
        typeName = field.typename,
        static = field.isStatic
    }
    return info
end

function classToJson(classId)
    local info = {
          className = mono_class_getName(classId),
          fields = {}
    }

    local fields = mono_class_enumFields(classId)

    for i=1, #fields do
        info.fields[i] = fieldToJson(fields[i])
    end

    return info
end

function enumerateAssemblyCsharp(imageId)
    local classes = mono_image_enumClasses(imageId)
    local output = {}

    for i=1, #classes do
        local classId = classes[i].class
        local info = classToJson(classId)
        output[i] = info
    end
    return output
end

function main()
    local assemblies = mono_enumAssemblies()
    for _, assemblyId in pairs(assemblies) do
        local imageId = mono_getImageFromAssembly(assemblyId)
        local imageName = mono_image_get_name(imageId)
        if imageName == "Assembly-CSharp" then
           printf("%s found!", imageName)
           local info = enumerateAssemblyCsharp(imageId)
           local encoded = json.encode(info)
           print("done")
           f:write(encoded)
           f:close()
           break
        end
    end
end
