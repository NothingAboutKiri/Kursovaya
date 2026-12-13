SELECT t.public_ref AS ref, t.bumped_at, t.subject, COUNT(r.id) AS replies
FROM coursework.posts t
JOIN coursework.boards b ON b.id = t.board_id
LEFT JOIN coursework.posts r ON r.parent_id = t.id AND NOT r.is_deleted AND NOT r.is_hidden
WHERE t.is_thread AND NOT t.is_deleted AND NOT t.is_hidden AND b.slug = $3
GROUP BY t.id
ORDER BY
    CASE WHEN $1::boolean AND $2::boolean THEN COUNT(r.id) END ASC,
    CASE WHEN $1::boolean AND NOT $2 THEN COUNT(r.id) END DESC,
    CASE WHEN NOT $1 AND $2 THEN t.bumped_at END ASC,
    CASE WHEN NOT $1 AND NOT $2 THEN t.bumped_at END DESC,
    t.id DESC
