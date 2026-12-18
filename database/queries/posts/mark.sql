UPDATE coursework.posts SET body = $2, subject = $3, author = $4, is_flagged = true
WHERE public_ref = $1
