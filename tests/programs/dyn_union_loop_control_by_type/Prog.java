class Point {
    int x;
    int y;

    Point(int x, int y) {
        this.x = x;
        this.y = y;
    }

    int sum() {
        return x + y;
    }
}

class Box {
    Object value;
    Box next;

    Box(Object value, Box next) {
        this.value = value;
        this.next = next;
    }
}

public class Prog {
    public static void run() {
        Box list = new Box(1, new Box("skip", new Box(2, new Box(new Point(4, 4), new Box(100, null)))));
        int total = 0;
        int stoppedAt = 0;
        while (list != null) {
            Object v = list.value;
            list = list.next;
            if (v instanceof String) {
                System.out.println("skipping " + v);
                continue;
            }
            if (v instanceof Point) {
                stoppedAt = ((Point) v).sum();
                break;
            }
            total += (Integer) v;
        }
        System.out.println(total + " " + stoppedAt);
        System.out.println(list == null ? "end" : "stopped early");
    }
}
