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

class Wrapper {
    Object value;

    Wrapper(Object value) {
        this.value = value;
    }

    int weight() {
        if (value instanceof Point) {
            return ((Point) value).sum();
        }
        return (Integer) value;
    }
}

public class Prog {
    public static void run() {
        System.out.println(new Wrapper(new Point(6, 7)).weight());
        System.out.println(new Wrapper(40).weight());
    }
}
