xi.test.helpers = xi.test.helpers or {}

---@param cleanup? fun(mob: CTestEntity)
---@return fun(target: CTestEntity)
function xi.test.helpers.useUnkillableMob(cleanup)
    local mob

    after_each(function()
        if mob then
            local target = mob
            mob = nil
            target:setUnkillable(false)
            if cleanup then
                cleanup(target)
            end
        end
    end)

    return function(target)
        assert(not mob, 'this fixture already has an unkillable mob')
        mob = target
        target:setUnkillable(true)
    end
end
