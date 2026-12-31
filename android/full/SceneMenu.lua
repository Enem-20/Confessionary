-- The packed scene list determines the range, including development scenes.
function Navigate(current, count, direction)
    return (current + direction) % count
end
