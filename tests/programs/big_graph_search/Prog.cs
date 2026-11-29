using System;

class Edge
{
    public GraphNode to;
    public Edge next;

    public Edge(GraphNode to, Edge next)
    {
        this.to = to;
        this.next = next;
    }
}

class GraphNode
{
    public string name;
    public Edge edges = null;
    public int dist = -1;
    public GraphNode via = null;
    public int group = 0;
    public GraphNode next;

    public GraphNode(string name, GraphNode next)
    {
        this.name = name;
        this.next = next;
    }
}

class QueueCell
{
    public GraphNode node;
    public QueueCell next = null;

    public QueueCell(GraphNode node)
    {
        this.node = node;
    }
}

class Graph
{
    public GraphNode nodes = null;
    public int count = 0;

    public GraphNode node(string name)
    {
        GraphNode n = nodes;
        while (n != null)
        {
            if (n.name == name)
            {
                return n;
            }
            n = n.next;
        }
        nodes = new GraphNode(name, nodes);
        count++;
        return nodes;
    }

    public Graph connect(string a, string b)
    {
        GraphNode x = node(a);
        GraphNode y = node(b);
        x.edges = new Edge(y, x.edges);
        y.edges = new Edge(x, y.edges);
        return this;
    }

    public void reset()
    {
        GraphNode n = nodes;
        while (n != null)
        {
            n.dist = -1;
            n.via = null;
            n = n.next;
        }
    }

    public void bfs(string start)
    {
        reset();
        GraphNode s = node(start);
        s.dist = 0;
        QueueCell head = new QueueCell(s);
        QueueCell tail = head;
        while (head != null)
        {
            GraphNode at = head.node;
            head = head.next;
            Edge e = at.edges;
            while (e != null)
            {
                if (e.to.dist == -1)
                {
                    e.to.dist = at.dist + 1;
                    e.to.via = at;
                    QueueCell cell = new QueueCell(e.to);
                    if (head == null)
                    {
                        head = cell;
                    }
                    else
                    {
                        tail.next = cell;
                    }
                    tail = cell;
                }
                e = e.next;
            }
        }
    }

    public string path(string from, string to)
    {
        bfs(from);
        GraphNode n = node(to);
        if (n.dist == -1)
        {
            return "no path from " + from + " to " + to;
        }
        string out_ = "";
        while (n != null)
        {
            out_ = n.name + (out_ == "" ? "" : "-" + out_);
            n = n.via;
        }
        return out_;
    }

    public int mark(GraphNode n, int group)
    {
        if (n.group != 0)
        {
            return 0;
        }
        n.group = group;
        int size = 1;
        Edge e = n.edges;
        while (e != null)
        {
            size += mark(e.to, group);
            e = e.next;
        }
        return size;
    }

    public string components()
    {
        int groups = 0;
        string sizes = "";
        GraphNode n = nodes;
        while (n != null)
        {
            if (n.group == 0)
            {
                groups++;
                sizes = sizes + mark(n, groups) + " ";
            }
            n = n.next;
        }
        return groups + " groups: " + sizes;
    }
}

public class Prog
{
    public static void run()
    {
        Graph g = new Graph();
        g.connect("a", "b").connect("b", "c").connect("c", "d").connect("a", "e").connect("e", "d").connect("d", "f");
        g.connect("x", "y").connect("y", "z");
        g.node("solo");
        g.bfs("a");
        string dists = "";
        GraphNode n = g.nodes;
        while (n != null)
        {
            dists = n.name + ":" + n.dist + " " + dists;
            n = n.next;
        }
        Console.WriteLine(dists);
        Console.WriteLine(g.path("a", "f"));
        Console.WriteLine(g.path("b", "e"));
        Console.WriteLine(g.path("c", "z"));
        Console.WriteLine(g.path("z", "x"));
        Console.WriteLine(g.components() + "of " + g.count);
    }
}
