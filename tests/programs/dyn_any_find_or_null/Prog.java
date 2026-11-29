class Node {
    int value;
    Object next;

    Node(int value, Object next) {
        this.value = value;
        this.next = next;
    }
}

public class Prog {
    static Object find(Object list, int wanted) {
        while (list != null) {
            if (((Node) list).value == wanted) {
                return list;
            }
            list = ((Node) list).next;
        }
        return null;
    }

    static String report(Object list, int wanted) {
        Object hit = find(list, wanted);
        if (hit != null) {
            Node node = (Node) hit;
            return "found " + node.value + (node.next != null ? " before " + ((Node) node.next).value : " at the end");
        }
        return "no " + wanted;
    }

    public static void run() {
        Object list = new Node(1, new Node(2, new Node(3, null)));
        System.out.println(report(list, 2));
        System.out.println(report(list, 3));
        System.out.println(report(list, 7));
    }
}
