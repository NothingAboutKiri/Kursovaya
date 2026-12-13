UPDATE coursework.posts SET bumped_at = GREATEST(bumped_at, $2)
WHERE id = $1
