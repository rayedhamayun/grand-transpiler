class Node {
    int value;
    Object next;

    Node(int value, Object next) {
        this.value = value;
        this.next = next;
    }
}

public class Prog {
    static Object at(Object list, Object index) {
        Object i = 0;
        while (list != null && (Integer) i < (Integer) index) {
            list = ((Node) list).next;
            i = (Integer) i + 1;
        }
        return list == null ? -1 : ((Node) list).value;
    }

    public static void run() {
        Object list = new Node(10, new Node(20, new Node(30, null)));
        Object i = 0;
        String line = "";
        while ((Integer) i < 5) {
            line = line + at(list, i) + " ";
            i = (Integer) i + 1;
        }
        System.out.println(line);
        System.out.println((Integer) at(list, 1) + (Integer) at(list, 2));
    }
}
