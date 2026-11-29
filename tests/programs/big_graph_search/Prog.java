class Edge {
    GraphNode to;
    Edge next;

    Edge(GraphNode to, Edge next) {
        this.to = to;
        this.next = next;
    }
}

class GraphNode {
    String name;
    Edge edges = null;
    int dist = -1;
    GraphNode via = null;
    int group = 0;
    GraphNode next;

    GraphNode(String name, GraphNode next) {
        this.name = name;
        this.next = next;
    }
}

class QueueCell {
    GraphNode node;
    QueueCell next = null;

    QueueCell(GraphNode node) {
        this.node = node;
    }
}

class Graph {
    GraphNode nodes = null;
    int count = 0;

    GraphNode node(String name) {
        for (GraphNode n = nodes; n != null; n = n.next) {
            if (n.name.equals(name)) {
                return n;
            }
        }
        nodes = new GraphNode(name, nodes);
        count++;
        return nodes;
    }

    Graph connect(String a, String b) {
        GraphNode x = node(a);
        GraphNode y = node(b);
        x.edges = new Edge(y, x.edges);
        y.edges = new Edge(x, y.edges);
        return this;
    }

    void reset() {
        for (GraphNode n = nodes; n != null; n = n.next) {
            n.dist = -1;
            n.via = null;
        }
    }

    void bfs(String start) {
        reset();
        GraphNode s = node(start);
        s.dist = 0;
        QueueCell head = new QueueCell(s);
        QueueCell tail = head;
        while (head != null) {
            GraphNode at = head.node;
            head = head.next;
            for (Edge e = at.edges; e != null; e = e.next) {
                if (e.to.dist == -1) {
                    e.to.dist = at.dist + 1;
                    e.to.via = at;
                    QueueCell cell = new QueueCell(e.to);
                    if (head == null) {
                        head = cell;
                    } else {
                        tail.next = cell;
                    }
                    tail = cell;
                }
            }
        }
    }

    String path(String from, String to) {
        bfs(from);
        GraphNode n = node(to);
        if (n.dist == -1) {
            return "no path from " + from + " to " + to;
        }
        String out = "";
        for (; n != null; n = n.via) {
            out = n.name + (out.equals("") ? "" : "-" + out);
        }
        return out;
    }

    int mark(GraphNode n, int group) {
        if (n.group != 0) {
            return 0;
        }
        n.group = group;
        int size = 1;
        for (Edge e = n.edges; e != null; e = e.next) {
            size += mark(e.to, group);
        }
        return size;
    }

    String components() {
        int groups = 0;
        String sizes = "";
        for (GraphNode n = nodes; n != null; n = n.next) {
            if (n.group == 0) {
                groups++;
                sizes = sizes + mark(n, groups) + " ";
            }
        }
        return groups + " groups: " + sizes;
    }
}

public class Prog {
    public static void run() {
        Graph g = new Graph();
        g.connect("a", "b").connect("b", "c").connect("c", "d").connect("a", "e").connect("e", "d").connect("d", "f");
        g.connect("x", "y").connect("y", "z");
        g.node("solo");
        g.bfs("a");
        String dists = "";
        for (GraphNode n = g.nodes; n != null; n = n.next) {
            dists = n.name + ":" + n.dist + " " + dists;
        }
        System.out.println(dists);
        System.out.println(g.path("a", "f"));
        System.out.println(g.path("b", "e"));
        System.out.println(g.path("c", "z"));
        System.out.println(g.path("z", "x"));
        System.out.println(g.components() + "of " + g.count);
    }
}
