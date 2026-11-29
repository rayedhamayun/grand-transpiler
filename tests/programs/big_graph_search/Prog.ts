class Edge {
    to: GraphNode;
    next: Edge | null;

    constructor(to: GraphNode, next: Edge | null) {
        this.to = to;
        this.next = next;
    }
}

class GraphNode {
    name: string;
    edges: Edge | null = null;
    dist = -1;
    via: GraphNode | null = null;
    group = 0;
    next: GraphNode | null;

    constructor(name: string, next: GraphNode | null) {
        this.name = name;
        this.next = next;
    }
}

class QueueCell {
    node: GraphNode;
    next: QueueCell | null = null;

    constructor(node: GraphNode) {
        this.node = node;
    }
}

class Graph {
    nodes: GraphNode | null = null;
    count = 0;

    node(name: string): GraphNode {
        let n = this.nodes;
        while (n !== null) {
            if (n.name === name) {
                return n;
            }
            n = n.next;
        }
        this.nodes = new GraphNode(name, this.nodes);
        this.count++;
        return this.nodes;
    }

    connect(a: string, b: string): Graph {
        const x = this.node(a);
        const y = this.node(b);
        x.edges = new Edge(y, x.edges);
        y.edges = new Edge(x, y.edges);
        return this;
    }

    reset(): void {
        let n = this.nodes;
        while (n !== null) {
            n.dist = -1;
            n.via = null;
            n = n.next;
        }
    }

    bfs(start: string): void {
        this.reset();
        const s = this.node(start);
        s.dist = 0;
        let head: QueueCell | null = new QueueCell(s);
        let tail = head;
        while (head !== null) {
            const at = head.node;
            head = head.next;
            let e = at.edges;
            while (e !== null) {
                if (e.to.dist === -1) {
                    e.to.dist = at.dist + 1;
                    e.to.via = at;
                    const cell = new QueueCell(e.to);
                    if (head === null) {
                        head = cell;
                    } else {
                        tail.next = cell;
                    }
                    tail = cell;
                }
                e = e.next;
            }
        }
    }

    path(from: string, to: string): string {
        this.bfs(from);
        let n: GraphNode | null = this.node(to);
        if (n.dist === -1) {
            return "no path from " + from + " to " + to;
        }
        let out = "";
        while (n !== null) {
            out = n.name + (out === "" ? "" : "-" + out);
            n = n.via;
        }
        return out;
    }

    mark(n: GraphNode, group: number): number {
        if (n.group !== 0) {
            return 0;
        }
        n.group = group;
        let size = 1;
        let e = n.edges;
        while (e !== null) {
            size += this.mark(e.to, group);
            e = e.next;
        }
        return size;
    }

    components(): string {
        let groups = 0;
        let sizes = "";
        let n = this.nodes;
        while (n !== null) {
            if (n.group === 0) {
                groups++;
                sizes = sizes + this.mark(n, groups) + " ";
            }
            n = n.next;
        }
        return groups + " groups: " + sizes;
    }
}

export function run(): void {
    const g = new Graph();
    g.connect("a", "b").connect("b", "c").connect("c", "d").connect("a", "e").connect("e", "d").connect("d", "f");
    g.connect("x", "y").connect("y", "z");
    g.node("solo");
    g.bfs("a");
    let dists = "";
    let n = g.nodes;
    while (n !== null) {
        dists = n.name + ":" + n.dist + " " + dists;
        n = n.next;
    }
    console.log(dists);
    console.log(g.path("a", "f"));
    console.log(g.path("b", "e"));
    console.log(g.path("c", "z"));
    console.log(g.path("z", "x"));
    console.log(g.components() + "of " + g.count);
}
