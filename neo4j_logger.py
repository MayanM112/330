import os
import sys
from datetime import datetime, timezone
from neo4j import GraphDatabase

URI = os.getenv("NEO4J_URI", "bolt://localhost:7687")
USER = os.getenv("NEO4J_USER", "neo4j")
PASSWORD = os.getenv("NEO4J_PASSWORD", "password")

def log_operation(username, op_name, inputs, result, exec_ms):
    driver = GraphDatabase.driver(URI, auth=(USER, PASSWORD))
    timestamp = datetime.now(timezone.utc).isoformat()
    cypher = """
    MERGE (u:User {username: $username})
    CREATE (o:Operation {
        name: $op_name,
        inputs: $inputs,
        execution_time_ms: $exec_ms,
        timestamp: $timestamp
    })
    CREATE (r:Result {
        value: $result,
        timestamp: $timestamp
    })
    CREATE (u)-[:PERFORMED]->(o)
    CREATE (o)-[:PRODUCED]->(r)
    """
    with driver.session() as session:
        session.run(
            cypher,
            username=username,
            op_name=op_name,
            inputs=inputs,
            result=str(result),
            exec_ms=float(exec_ms),
            timestamp=timestamp,
        )
    driver.close()

if __name__ == "__main__":
    if len(sys.argv) < 6:
        sys.exit(1)
    log_operation(sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4], sys.argv[5])
