import java.io.*;
import java.nio.file.*;
import com.badlogic.gdx.files.FileHandle;
import com.badlogic.gdx.graphics.g2d.TextureRegion;
import com.esotericsoftware.spine.*;
import com.esotericsoftware.spine.attachments.*;

// Headless import of the user's Spine data. No game or graphics context is started.
public final class RigSampler implements AttachmentLoader {
    public RegionAttachment newRegionAttachment(Skin skin,String name,String path){
        RegionAttachment a=new RegionAttachment(name);
        a.setRegion(new TextureRegion());return a;
    }
    public MeshAttachment newMeshAttachment(Skin skin,String name,String path){
        MeshAttachment a=new MeshAttachment(name);
        a.setRegion(new TextureRegion());return a;
    }
    public BoundingBoxAttachment newBoundingBoxAttachment(Skin skin,String name){return new BoundingBoxAttachment(name);}
    public PathAttachment newPathAttachment(Skin skin,String name){return new PathAttachment(name);}
    public static void main(String[] args)throws Exception{
        for(String line:Files.readAllLines(Paths.get("build/rigs/list.txt"))){
            String[] fields=line.split("\\|");
            String base="build/rigs/"+fields[0];
            SkeletonData data=new SkeletonJson(new RigSampler()).readSkeletonData(new FileHandle(base+".json"));
            try(DataOutputStream out=new DataOutputStream(new BufferedOutputStream(new FileOutputStream(base+".raw")))){
                for(int c=1;c<fields.length;c++){
                    Animation anim=data.findAnimation(fields[c]);
                    Skeleton sk=new Skeleton(data);
                    int n=Math.max(3,(int)Math.ceil(anim.getDuration()*24));
                    out.writeInt(n+1);
                    for(int k=0;k<=n;k++){
                        sk.setToSetupPose();
                        anim.apply(sk,0,anim.getDuration()*k/n,false,null);
                        sk.updateWorldTransform();
                        for(Bone b:sk.getBones()){
                            out.writeFloat(b.getA());out.writeFloat(b.getB());out.writeFloat(b.getWorldX());
                            out.writeFloat(b.getC());out.writeFloat(b.getD());out.writeFloat(b.getWorldY());
                        }
                        for(Slot s:sk.getDrawOrder()){
                            Attachment a=s.getAttachment();
                            if(!(a instanceof RegionAttachment || a instanceof MeshAttachment))continue;
                            out.writeInt(s.getData().getIndex());
                            out.writeUTF(a.getName());
                            out.writeInt(s.getColor().toIntBits());
                            int len=s.getAttachmentVertices().size;
                            out.writeInt(len);
                            for(int v=0;v<len;v++){
                                float d=s.getAttachmentVertices().get(v);
                                if(a instanceof MeshAttachment && ((MeshAttachment)a).getBones()==null)
                                    d-=((MeshAttachment)a).getVertices()[v];
                                out.writeFloat(d);
                            }
                        }
                        out.writeInt(-1);
                    }
                }
            }
        }
    }
}