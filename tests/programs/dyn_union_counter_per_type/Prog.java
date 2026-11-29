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
        Box list = new Box(3, new Box("ab", new Box(new Point(2, 2), new Box(5, new Box("c", null)))));
        int numbers = 0;
        int total = 0;
        String text = "";
        int points = 0;
        while (list != null) {
            Object v = list.value;
            if (v instanceof Integer) {
                numbers++;
                total += (Integer) v;
            } else if (v instanceof String) {
                text = text + v;
            } else {
                points += ((Point) v).sum();
            }
            list = list.next;
        }
        System.out.println(numbers + " " + total);
        System.out.println(text);
        System.out.println(points);
    }
}
