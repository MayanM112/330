
MATCH (s:Service)-[:GENERATED]->(e:ServiceEvent)
RETURN s.name AS Service, s.host AS Host, e.event_type AS EventType,
       e.status AS Status, e.severity AS Severity, e.details AS Details,
       e.timestamp AS Timestamp
ORDER BY e.timestamp DESC;


MATCH (s:Service)-[:GENERATED]->(e:ServiceEvent)
WHERE e.status = "FAILED" OR e.event_type = "ERROR"
RETURN s.name AS Service, e.event_type AS EventType, e.severity AS Severity,
       e.details AS ErrorDetails, e.timestamp AS Timestamp
ORDER BY e.timestamp DESC;


MATCH (s:Service {name: "myshell.service"})-[:GENERATED]->(e:ServiceEvent)
RETURN e.event_type AS EventType, e.status AS Status, count(e) AS EventCount
ORDER BY EventCount DESC;
