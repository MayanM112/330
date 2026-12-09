
import os
import sys
import socket
from datetime import datetime, timezone
from neo4j import GraphDatabase

def log_service_event(service_name, event_type, status, severity, details):
    uri = os.getenv("NEO4J_URI", "bolt://localhost:7687")
    user = os.getenv("NEO4J_USER", "neo4j")
    password = os.getenv("NEO4J_PASSWORD", "password123")
    hostname = socket.gethostname()
    timestamp = datetime.now(timezone.utc).isoformat()

    cypher = """
    MERGE (s:Service {name: $service_name, host: $hostname})
    CREATE (e:ServiceEvent {
        event_type: $event_type,
        status: $status,
        severity: $severity,
        details: $details,
        timestamp: $timestamp
    })
    CREATE (s)-[:GENERATED]->(e)
    """

    try:
        driver = GraphDatabase.driver(uri, auth=(user, password))
        with driver.session() as session:
            session.run(
                cypher,
                service_name=service_name,
                hostname=hostname,
                event_type=event_type,
                status=status,
                severity=severity,
                details=details,
                timestamp=timestamp,
            )
        driver.close()
    except Exception as exc:
        sys.stderr.write(f"Neo4j service logging error: {exc}\n")

if __name__ == "__main__":
    if len(sys.argv) >= 6:
        log_service_event(sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4], sys.argv[5])
