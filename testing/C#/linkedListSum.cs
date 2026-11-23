using System;

class Node
{
    public int value;
    public Node next;

    public Node(int value)
    {
        this.value = value;
    }
}

class LinkedList
{
    public Node head;
    public Node tail;
    public int length;

    public void Append(int value)
    {
        Node node = new Node(value);
        if (tail == null)
        {
            head = node;
        }
        else
        {
            tail.next = node;
        }
        tail = node;
        length++;
    }

    public void Reverse()
    {
        Node previous = null;
        Node current = head;
        tail = head;
        while (current != null)
        {
            Node following = current.next;
            current.next = previous;
            previous = current;
            current = following;
        }
        head = previous;
    }

    public int WeightedSum()
    {
        int total = 0;
        int position = 1;
        for (Node n = head; n != null; n = n.next)
        {
            total += n.value * position;
            position++;
        }
        return total;
    }
}

public static class LinkedListSum
{
    public static int ListScore(int n)
    {
        LinkedList list = new LinkedList();
        for (int i = 1; i <= n; i++)
        {
            list.Append(i * 3 % 7);
        }
        list.Reverse();
        return list.WeightedSum() * 1000 + list.length;
    }
}
