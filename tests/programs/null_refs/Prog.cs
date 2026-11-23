using System;

class Node
{
    public int value;
    public Node next;

    public Node(int value, Node next)
    {
        this.value = value;
        this.next = next;
    }
}

class Stack
{
    public Node top = null;
    public int size = 0;

    public void Push(int value)
    {
        top = new Node(value, top);
        size++;
    }

    public int Pop()
    {
        int value = top.value;
        top = top.next;
        size--;
        return value;
    }

    public bool IsEmpty()
    {
        return top == null;
    }

    public int Sum()
    {
        int total = 0;
        Node current = top;
        while (current != null)
        {
            total += current.value;
            current = current.next;
        }
        return total;
    }
}

class Tree
{
    public int key;
    public Tree left;
    public Tree right;

    public Tree(int key)
    {
        this.key = key;
    }

    public void Insert(int value)
    {
        if (value < key)
        {
            if (left == null)
            {
                left = new Tree(value);
            }
            else
            {
                left.Insert(value);
            }
        }
        else if (right == null)
        {
            right = new Tree(value);
        }
        else
        {
            right.Insert(value);
        }
    }

    public int Height()
    {
        int l = left == null ? 0 : left.Height();
        int r = right == null ? 0 : right.Height();
        return 1 + (l > r ? l : r);
    }

    public int Count()
    {
        return 1 + (left != null ? left.Count() : 0) + (right != null ? right.Count() : 0);
    }
}

public class Prog
{
    static Node Find(Node head, int value)
    {
        for (Node n = head; n != null; n = n.next)
        {
            if (n.value == value)
            {
                return n;
            }
        }
        return null;
    }

    static string Show(Node node)
    {
        return node == null ? "missing" : "found " + node.value;
    }

    public static void run()
    {
        Stack s = new Stack();
        for (int i = 1; i <= 5; i++)
        {
            s.Push(i * i);
        }
        Console.WriteLine(s.Sum());
        Console.WriteLine(s.Pop() + " " + s.Pop());
        Console.WriteLine(s.size);
        Console.WriteLine(Show(Find(s.top, 4)));
        Console.WriteLine(Show(Find(s.top, 25)));
        Console.WriteLine(Show(null));
        while (!s.IsEmpty())
        {
            s.Pop();
        }
        Console.WriteLine(s.size + " " + (s.top == null ? "empty" : "not empty"));

        Tree t = new Tree(50);
        t.Insert(30);
        t.Insert(70);
        t.Insert(20);
        t.Insert(40);
        t.Insert(60);
        t.Insert(10);
        Console.WriteLine(t.Height() + " " + t.Count());
        Console.WriteLine(t.left.left.left.key);
        Console.WriteLine(t.right.right == null ? "no right-right" : "right-right");
    }
}
