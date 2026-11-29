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

class Parser {
    Object parse(String text) {
        if (text.equals("origin")) {
            return new Point(0, 0);
        }
        if (text.equals("seven")) {
            return 7;
        }
        return text;
    }
}

public class Prog {
    public static void run() {
        Parser p = new Parser();
        Object a = p.parse("origin");
        Object b = p.parse("seven");
        Object c = p.parse("other");
        System.out.println(a instanceof Point ? "point " + ((Point) a).sum() : "not a point");
        System.out.println(b instanceof Integer ? "number " + ((Integer) b * 3) : "not a number");
        System.out.println(c instanceof String ? "text " + c : "not text");
    }
}
