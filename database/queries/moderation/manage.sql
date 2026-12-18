SELECT public_ref AS ref, subject FROM coursework.posts
WHERE is_thread AND NOT is_deleted
ORDER BY bumped_at DESC
