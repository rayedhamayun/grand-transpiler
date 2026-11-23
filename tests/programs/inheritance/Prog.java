abstract class Shape {
    static int created = 0;
    protected String label;

    Shape(String label) {
        this.label = label;
        created++;
    }

    abstract int area();

    String name() {
        return "shape";
    }

    String describe() {
        return label + ": " + name() + " with area " + area();
    }
}

class Rect extends Shape {
    int width;
    int height;

    Rect(String label, int width, int height) {
        super(label);
        this.width = width;
        this.height = height;
    }

    int area() {
        return width * height;
    }

    String name() {
        return "rect " + width + "x" + height;
    }
}

class Square extends Rect {
    Square(String label, int side) {
        super(label, side, side);
    }

    String name() {
        return "square, a kind of " + super.name();
    }

    int side() {
        return width;
    }
}

class Blob extends Shape {
    Blob() {
        super("blob");
    }

    int area() {
        return 7;
    }
}

class Node {
    Shape shape;
    Node next;

    Node(Shape shape, Node next) {
        this.shape = shape;
        this.next = next;
    }
}

public class Prog {
    static int totalArea(Node list) {
        int total = 0;
        for (Node n = list; n != null; n = n.next) {
            total += n.shape.area();
        }
        return total;
    }

    public static void run() {
        Rect r = new Rect("r", 2, 5);
        Square s = new Square("s", 3);
        Shape b = new Blob();
        Node list = new Node(r, new Node(s, new Node(b, null)));
        for (Node n = list; n != null; n = n.next) {
            System.out.println(n.shape.describe());
        }
        System.out.println(totalArea(list));
        System.out.println(Shape.created);

        int squares = 0;
        int sides = 0;
        for (Node n = list; n != null; n = n.next) {
            if (n.shape instanceof Square) {
                squares++;
                sides += ((Square) n.shape).side();
            }
        }
        System.out.println(squares + " " + sides);

        Rect bigger = r.area() > s.area() ? r : s;
        System.out.println(bigger.name());
        Shape same = s;
        System.out.println(same == s ? "same" : "different");
        System.out.println(b instanceof Rect ? "rect" : "not a rect");
    }
}
