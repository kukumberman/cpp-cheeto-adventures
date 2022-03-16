print("#")

function prettyBytes(value)
    if (value == 0) then
        return '0 b'
    end

    local units = { 'b', 'kB', 'MB', 'GB', 'TB' }
    local number = math.floor(math.log(value) / math.log(1024))
    local f = (value / math.pow(1024, math.floor(number)))
    local s = units[number + 1] -- use +1 since its lua
    return string.format("%.2f %s", f, s)
end

function scan(signature)
    local list = AOBScan(signature)

    if (list == nil) then
        return
    end

    if (list.Count == 1) then
        local address = tonumber(list[0], 16)
        local offset = address - gameAssembly.address
        return { address = address, offset = offset }
    else
        local message = string.format("Found %d matches for signature <%s>, please chose wisely", list.Count, signature)
        messageDialog(message, mtWarning, mbOK)
    end

    list.destroy()
end

HANDLE_SHOOTING_SIGNATURE = "40 55 53 48 8d 6c 24 ? 48 81 ec ? ? ? ? 80 3d ? ? ? ? ? 48 8b d9 75 ? 8b 0d ? ? ? ? e8 ? ? ? ? c6 05 ? ? ? ? ? 48 8b 83"

-- this signatures is callers
WeaponAccuracy_Shoot = "e8 ? ? ? ? 48 8b 8b ? ? ? ? 48 85 c9 0f 84 ? ? ? ? 48 8b 49 ? 48 85 c9 0f 84 ? ? ? ? 33 d2 e8 ? ? ? ? 48 85 c0 0f 84 ? ? ? ? 45 33 c0"
FPController_AddRecoil = "e8 ? ? ? ? 48 8b 05 ? ? ? ? 48 8b 88 ? ? ? ? 48 8b 09 48 85 c9 0f 84 ? ? ? ? 45 33 c9"
RecoilSimulator_Fire = "e8 ? ? ? ? 48 8b 4b ? 48 85 c9 0f 84 ? ? ? ? 48 8b 15 ? ? ? ? 45 33 c9 45 8d 41"

--[[
offet relative to FirstPerson.Tools.WeaponManager.HandleShooting function
0x347 - WeaponAccuracy:Shoot -> (call GameAssembly.dll+FFE8C0) (spread)
0xCFE - FPController:AddRecoil -> (call GameAssembly.dll+41DE20) (euler angles)
0xD27 - RecoilSimulator:Fire -> (call GameAssembly.dll+351500) (weapon procedural animation)
--]]

gameAssembly = {
    address = getAddress("GameAssembly.dll"),
    size = getModuleSize("GameAssembly.dll")
}

printf("GameAssembly.dll base: %X", gameAssembly.address)
printf("GameAssembly.dll size: %s", prettyBytes(gameAssembly.size))

function findShooting()
    local func = scan(HANDLE_SHOOTING_SIGNATURE)

    if (func) then
        printf("HandleShooting: GameAssembly.dll+%X (%X)", func.offset, func.address)

        printf("%X", scan(WeaponAccuracy_Shoot).address - func.address)
        printf("%X", scan(FPController_AddRecoil).address - func.address)
        printf("%X", scan(RecoilSimulator_Fire).address - func.address)
    else
        print("HANDLE_SHOOTING_SIGNATURE not found")
    end
end

function findPlayerNetworkStatic()
    local signature = "00 00 C8 42 00 00 0C 42"
    local list = AOBScan(signature)
    if (list) then
        local address = list[0]
        list.destroy()
        printf("player network static base %s", address)
    end
end


findShooting()
findPlayerNetworkStatic()







