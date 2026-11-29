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
    Object item = 0;
}

public class Prog {
    static String inspect(Box box) {
        Object item = box.item;
        if (item instanceof Point) {
            return "box holds point " + ((Point) item).sum();
        }
        return "box holds " + item;
    }

    public static void run() {
        Box box = new Box();
        System.out.println(inspect(box));
        box.item = new Point(4, 4);
        System.out.println(inspect(box));
    }
}
