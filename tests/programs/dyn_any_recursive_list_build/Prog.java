class Node {
    int value;
    Object next;

    Node(int value, Object next) {
        this.value = value;
        this.next = next;
    }
}

public class Prog {
    static Object build(int n) {
        if (n == 0) {
            return null;
        }
        return new Node(n, build(n - 1));
    }

    static int total(Object list) {
        if (list == null) {
            return 0;
        }
        return ((Node) list).value + total(((Node) list).next);
    }

    static String render(Object list) {
        return list == null ? "." : ((Node) list).value + ">" + render(((Node) list).next);
    }

    public static void run() {
        Object list = build(4);
        System.out.println(total(list));
        System.out.println(render(list));
        System.out.println(render(build(0)));
        System.out.println(total(build(10)));
    }
}
