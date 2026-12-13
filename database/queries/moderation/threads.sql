SELECT public_ref AS ref FROM coursework.posts
WHERE is_thread AND NOT is_deleted AND NOT is_hidden
ORDER BY id
