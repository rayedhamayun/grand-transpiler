class Node {
    int value;
    Node next;

    Node(int value, Node next) {
        this.value = value;
        this.next = next;
    }
}

class Stack {
    Node top = null;
    int size = 0;

    void push(int value) {
        top = new Node(value, top);
        size++;
    }

    int pop() {
        int value = top.value;
        top = top.next;
        size--;
        return value;
    }

    boolean isEmpty() {
        return top == null;
    }

    int sum() {
        int total = 0;
        Node current = top;
        while (current != null) {
            total += current.value;
            current = current.next;
        }
        return total;
    }
}

class Tree {
    int key;
    Tree left;
    Tree right;

    Tree(int key) {
        this.key = key;
    }

    void insert(int value) {
        if (value < key) {
            if (left == null) {
                left = new Tree(value);
            } else {
                left.insert(value);
            }
        } else if (right == null) {
            right = new Tree(value);
        } else {
            right.insert(value);
        }
    }

    int height() {
        int l = left == null ? 0 : left.height();
        int r = right == null ? 0 : right.height();
        return 1 + (l > r ? l : r);
    }

    int count() {
        return 1 + (left != null ? left.count() : 0) + (right != null ? right.count() : 0);
    }
}

public class Prog {
    static Node find(Node head, int value) {
        for (Node n = head; n != null; n = n.next) {
            if (n.value == value) {
                return n;
            }
        }
        return null;
    }

    static String show(Node node) {
        return node == null ? "missing" : "found " + node.value;
    }

    public static void run() {
        Stack s = new Stack();
        for (int i = 1; i <= 5; i++) {
            s.push(i * i);
        }
        System.out.println(s.sum());
        System.out.println(s.pop() + " " + s.pop());
        System.out.println(s.size);
        System.out.println(show(find(s.top, 4)));
        System.out.println(show(find(s.top, 25)));
        System.out.println(show(null));
        while (!s.isEmpty()) {
            s.pop();
        }
        System.out.println(s.size + " " + (s.top == null ? "empty" : "not empty"));

        Tree t = new Tree(50);
        t.insert(30);
        t.insert(70);
        t.insert(20);
        t.insert(40);
        t.insert(60);
        t.insert(10);
        System.out.println(t.height() + " " + t.count());
        System.out.println(t.left.left.left.key);
        System.out.println(t.right.right == null ? "no right-right" : "right-right");
    }
}
