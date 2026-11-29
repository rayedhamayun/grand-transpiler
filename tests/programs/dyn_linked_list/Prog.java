class Node {
    int value;
    Object next;

    Node(int value, Object next) {
        this.value = value;
        this.next = next;
    }
}

public class Prog {
    static int total(Object head) {
        int sum = 0;
        Object node = head;
        while (node != null) {
            sum = sum + ((Node) node).value;
            node = ((Node) node).next;
        }
        return sum;
    }

    public static void run() {
        Node list = new Node(1, new Node(2, new Node(3, null)));
        System.out.println(total(list));
        System.out.println(total(null));
    }
}
