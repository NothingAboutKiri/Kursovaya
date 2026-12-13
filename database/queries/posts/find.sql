SELECT p.public_ref AS ref, COALESCE(t.public_ref, p.public_ref) AS thread_ref, p.created_at,
       p.is_deleted, p.is_flagged, p.is_hidden,
       p.author, p.subject, p.body, p.trip_hash, pb.slug AS board
FROM coursework.posts p
JOIN coursework.boards pb ON pb.id = p.board_id
LEFT JOIN coursework.posts t ON t.id = p.parent_id
WHERE NOT p.is_deleted
    AND ($1::boolean = false OR p.is_flagged)
    AND ($2::text = '' OR p.public_ref = $2)
    AND ($3::text = '' OR COALESCE(t.public_ref, p.public_ref) = $3)
    AND ($4::text = '' OR p.trip_hash = $4)
    AND strpos(p.body, $5::text) > 0
ORDER BY p.id
