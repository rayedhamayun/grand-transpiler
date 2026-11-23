class Node {
    int value;
    Node next;

    Node(int value) {
        this.value = value;
    }
}

class LinkedList {
    Node head;
    Node tail;
    int length;

    void append(int value) {
        Node node = new Node(value);
        if (tail == null) {
            head = node;
        } else {
            tail.next = node;
        }
        tail = node;
        length++;
    }

    void reverse() {
        Node previous = null;
        Node current = head;
        tail = head;
        while (current != null) {
            Node following = current.next;
            current.next = previous;
            previous = current;
            current = following;
        }
        head = previous;
    }

    int weightedSum() {
        int total = 0;
        int position = 1;
        for (Node n = head; n != null; n = n.next) {
            total += n.value * position;
            position++;
        }
        return total;
    }
}

public class LinkedListSum {

    public static int listScore(int n) {
        LinkedList list = new LinkedList();
        for (int i = 1; i <= n; i++) {
            list.append(i * 3 % 7);
        }
        list.reverse();
        return list.weightedSum() * 1000 + list.length;
    }
}
