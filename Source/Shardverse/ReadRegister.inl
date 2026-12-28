    if(P->Reading && Fold::Near(P)){
        const float Size=FMath::Min(1.25f,FMath::Min((W-36)/1024,(H-96)/512));
        const float Left=W/2-512*Size, Top=H/2-256*Size;
        Rect(FLinearColor(.005,.009,.018,.74),0,0,W,H);
        Rect(Back,Left+5,Top+8,1024*Size,512*Size);
        if(RegisterArt) DrawTexture(RegisterArt,Left*Scale,Top*Scale,1024*Size*Scale,512*Size*Scale,
            0,0,1,1,FLinearColor::White);
        else Rect(TextIvory,Left,Top,1024*Size,512*Size);
        const FLinearColor Red(.31,.035,.013), Pen(.014,.035,.04);
        auto Write=[&](const TCHAR* Text,float X,float Y,FLinearColor Colour,float Em=1.2f){
            float Width,Height;
            GetTextSize(Text,Width,Height,Face);
            const float FontSize=FMath::Min(Em,376.f/FMath::Max(Width,1.f));
            DrawText(Text,Colour,(Left+(X-Width*FontSize*.5f)*Size)*Scale,
                 (Top+Y*Size)*Scale,Face,Size*Scale*FontSize);
        };
        const bool Lit=GS->Signals>=2, Dry=GS->Verdict==1;
        const bool BackPage=P->ReversePage;
        Center(TEXT("W I D O W ' S   F O L D     /     Book of marriages"),TextGold,W/2,Top-33);
        const TCHAR* BeforeRoad=!GS->Verdict?TEXT("Return to the bell in Bellwater."):
            GS->Names==1?TEXT("Speak the fifteenth name at the bell."):
            Dry?TEXT("Listen to Ista at the well."):TEXT("Listen to Oran on the First Quay.");
        if(!BackPage){
            Write(TEXT("The fifteenth entry"),264,127,Red,1.55);
            Write(TEXT("Lysa of the west bank"),264,166,Pen);
            Write(TEXT("and Vey, net maker"),264,198,Pen);
            Write(TEXT("One house. Two rings."),264,254,Pen);
            Write(TEXT("One ring sewn into the net."),264,286,Pen);
            Write(TEXT("Witnessed by Tomas"),264,330,Red);
            Write(TEXT("In the clerk's hand"),760,127,Red,1.55);
            Write(TEXT("Lysa, lost at sea."),760,184,Pen);
            if(Lit){
                Line(Left+661*Size,Top+200*Size,Left+856*Size,Top+190*Size,Red,2);
                Write(TEXT("I withdraw this entry."),760,238,Red);
                Write(TEXT("She held the lamp while I wrote it."),760,270,Pen);
                Write(TEXT("Tomas"),760,330,Red);
            }else{
                Write(TEXT("The ink stops at the waterline."),760,250,Pen);
                Write(GS->Names<2?BeforeRoad:GS->Signals==1?TEXT("Take the ring to Tomas."):TEXT("Find the net maker at Brinefold."),760,314,Red);
            }
        }else{
            Write(TEXT("Siv's rubbing"),264,127,Red,1.55);
            Write(TEXT("Fourteen names cut in salt."),264,182,Pen);
            Write(TEXT("A fifteenth in the paper."),264,214,Pen);
            Write(!GS->Verdict?TEXT("The sheet is still damp."):Dry?TEXT("Sunlight shows the needle holes."):
                  TEXT("Salt has lifted the ink."),264,280,Pen);
            Write(Lit?TEXT("L Y S A"):TEXT("L   .   .   A"),264,328,Red,1.5);
            Write(Lit?TEXT("On the reverse"):TEXT("A second hand"),760,127,Red,1.55);
            if(Lit){
                Write(TEXT("Vey, leave the latch up."),760,184,Pen);
                Write(Dry?TEXT("The crossing is gone."):TEXT("The water is inside the house."),760,225,Pen);
                Write(Dry?TEXT("I'll come by the high road."):TEXT("I'll come in through the loft."),760,257,Pen);
                Write(TEXT("Your wife"),760,324,Red);
            }else{
                Write(TEXT("Someone wrote from the other side."),760,197,Pen);
                Write(TEXT("The letters run into one another."),760,229,Pen);
                Write(GS->Names<2?BeforeRoad:GS->Signals==1?TEXT("Light the beacon with Tomas."):TEXT("Begin at the nets in Brinefold."),760,311,Red);
            }
        }
        Center(BackPage?TEXT("Left arrow    Return to the entry         B    Close"):
            TEXT("Right arrow    Turn the page         B    Close"),TextIvory,W/2,Top+512*Size+13);
        return;
    }
